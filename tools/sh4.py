"""sh4.py: a small SH-4 interpreter, for running the game's routines and our compiled ones side by side
(tools/difftest.py). Only what user-mode code of the game and Sega's libraries needs: the integer set, the
single-precision FPU with its two banks and the pair moves (FPSCR.FR, .SZ), fsca/fsrra/fipr/ftrv. No
exceptions, no MMU, no devices: memory is the 32 MB of RAM at 8C000000 (and its mirrors); any other address
raises Hardware. FPSCR.PR = 1 (double precision) arithmetic raises Unsupported.

    mem = Mem(base)                # base: the 0x2000000 bytes of RAM to start from; it is never changed
    cpu = CPU(mem)
    cpu.hooks[addr] = fn           # fn(cpu) runs in place of the routine at addr, then returns to PR
    cpu.call(addr, r4, r5, ...)    # runs until the routine returns; integer arguments (floats: cpu.fr[4..] first)
"""
import ctypes
import math
import os
import struct
import subprocess


def _fpu_lib():
    """the bit-exact FIPR, FTRV, FSCA and FSRRA (third_party/sh4_fpu, verified against a real SH-4), through
    tools/sh4fpu.c, built into tools/build/libsh4fpu.so when it is missing or older than its sources"""
    here = os.path.dirname(os.path.abspath(__file__))
    src = [os.path.join(here, 'sh4fpu.c'), os.path.join(here, '..', 'third_party', 'sh4_fpu', 'sh4_fpu_approx.h')]
    so = os.path.join(here, 'build', 'libsh4fpu.so')
    if not os.path.exists(so) or os.path.getmtime(so) < max(os.path.getmtime(f) for f in src):
        os.makedirs(os.path.dirname(so), exist_ok=True)
        tmp = so + f'.{os.getpid()}'
        subprocess.run(['gcc', '-O2', '-shared', '-fPIC', '-o', tmp, src[0]], check=True)
        os.replace(tmp, so)
    lib = ctypes.CDLL(so)
    u, a4, a16 = ctypes.c_uint32, ctypes.c_uint32 * 4, ctypes.c_uint32 * 16
    lib.h_fipr.restype, lib.h_fipr.argtypes = u, [a4, a4, u, u]
    lib.h_ftrv.restype, lib.h_ftrv.argtypes = None, [a16, a4, u]
    lib.h_fsca.restype, lib.h_fsca.argtypes = None, [u, u, ctypes.POINTER(u), ctypes.POINTER(u)]
    lib.h_fsrra.restype, lib.h_fsrra.argtypes = u, [u, u]
    return lib, a4, a16


_FPU, _A4, _A16 = _fpu_lib()

RAM_BASE, RAM_SIZE = 0x0C000000, 0x02000000      # the NAOMI's 32 MB
RETURN = 0x8CFFFFF0          # the address a called routine returns to


class Hardware(Exception):
    pass


class Unsupported(Exception):
    pass


class Limit(Exception):
    pass


def f2b(x):
    try:
        return struct.unpack('<I', struct.pack('<f', x))[0]
    except OverflowError:
        return 0x7F800000 if x > 0 else 0xFF800000


def b2f(b):
    return struct.unpack('<f', struct.pack('<I', b))[0]


def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


class Mem:
    """the RAM: a base image that is never changed, and a copy of each 4 KB page that is written to. So a run
    costs what it touches, not 32 MB, and two runs are compared by their written pages."""

    def __init__(self, base):
        self.base, self.pages = base, {}

    def page(self, k):
        p = self.pages.get(k)
        if p is None:
            p = self.pages[k] = bytearray(self.base[k << 12:(k + 1) << 12])
        return p

    def read(self, o, n):
        out = bytearray()
        while n:
            k, i = o >> 12, o & 0xFFF
            c = min(n, 0x1000 - i)
            p = self.pages.get(k)
            out += p[i:i + c] if p is not None else self.base[o:o + c]
            o += c
            n -= c
        return bytes(out)

    def write(self, o, data):
        j = 0
        while j < len(data):
            k, i = (o + j) >> 12, (o + j) & 0xFFF
            c = min(len(data) - j, 0x1000 - i)
            self.page(k)[i:i + c] = data[j:j + c]
            j += c


class CPU:
    def __init__(self, mem):
        self.mem = mem if isinstance(mem, Mem) else Mem(mem)
        self.r = [0] * 16
        self.fr = [0] * 16          # bits
        self.xf = [0] * 16
        self.pc = self.pr = self.gbr = self.mach = self.macl = self.fpul = 0
        self.t = self.q = self.m = 0
        self.sr = 0x500000F0             # privileged, interrupts masked: the bits a routine may read and restore
        self.fpscr = 0x00040000          # as the game's start sets it (8C021094): round to nearest, DN = 1
        self.hooks = {}
        self.steps = 0
        self.calls = []             # (target, r4, r5, r6, r7) of each jsr/bsr when trace is on
        self.trace = False
        self.stub, self.own = None, (0, 0)   # stub(cpu) in place of everything outside own (difftest's shallow runs)
        self.allow = None                    # allow(cpu): code outside own that runs anyway (a test's recorders)
        self.cover = None               # a set: every pc run is added (difftest's coverage)
        self.fmac_rounds = False    # fmac's product rounded to single before the add (difftest)
        # a test's hardware registers (difftest's t.devices): {physical address: value, or a list of values read in
        # turn, the last repeating}; a read there returns the value, a write is noted in dev_writes (compared between
        # the runs). Any other address outside the RAM still raises Hardware.
        self.devices = None
        self.dev_writes = []

    # --- memory ---
    def _o(self, a, n):
        o = (a & 0x1FFFFFFF) - RAM_BASE
        if not 0 <= o <= RAM_SIZE - n:
            raise Hardware(f'{a:08X} at pc {self.pc:08X}')
        return o

    def _dev(self, a):
        """the test's register at a, or None"""
        if self.devices is None:
            return None
        k = a & 0x1FFFFFFF
        return k if k in self.devices else None

    def _dev_read(self, k):
        v = self.devices[k]
        if isinstance(v, list):
            return v.pop(0) if len(v) > 1 else v[0]
        return v

    def r8(self, a):
        k = self._dev(a)
        if k is not None:
            return self._dev_read(k) & 0xFF
        o = self._o(a, 1)
        p = self.mem.pages.get(o >> 12)
        return p[o & 0xFFF] if p is not None else self.mem.base[o]

    def r16(self, a):
        k = self._dev(a)
        if k is not None:
            return self._dev_read(k) & 0xFFFF
        o = self._o(a, 2)
        i = o & 0xFFF
        if i <= 0xFFE:
            p = self.mem.pages.get(o >> 12)
            return struct.unpack_from('<H', p, i)[0] if p is not None else struct.unpack_from('<H', self.mem.base, o)[0]
        return int.from_bytes(self.mem.read(o, 2), 'little')

    def r32(self, a):
        k = self._dev(a)
        if k is not None:
            return self._dev_read(k) & 0xFFFFFFFF
        o = self._o(a, 4)
        i = o & 0xFFF
        if i <= 0xFFC:
            p = self.mem.pages.get(o >> 12)
            return struct.unpack_from('<I', p, i)[0] if p is not None else struct.unpack_from('<I', self.mem.base, o)[0]
        return int.from_bytes(self.mem.read(o, 4), 'little')

    def w8(self, a, v):
        k = self._dev(a)
        if k is not None:
            self.dev_writes.append((k, 1, v & 0xFF))
            return
        o = self._o(a, 1)
        self.mem.page(o >> 12)[o & 0xFFF] = v & 0xFF

    def w16(self, a, v):
        k = self._dev(a)
        if k is not None:
            self.dev_writes.append((k, 2, v & 0xFFFF))
            return
        o = self._o(a, 2)
        if o & 0xFFF <= 0xFFE:
            struct.pack_into('<H', self.mem.page(o >> 12), o & 0xFFF, v & 0xFFFF)
        else:
            self.mem.write(o, (v & 0xFFFF).to_bytes(2, 'little'))

    def w32(self, a, v):
        k = self._dev(a)
        if k is not None:
            self.dev_writes.append((k, 4, v & 0xFFFFFFFF))
            return
        o = self._o(a, 4)
        if o & 0xFFF <= 0xFFC:
            struct.pack_into('<I', self.mem.page(o >> 12), o & 0xFFF, v & 0xFFFFFFFF)
        else:
            self.mem.write(o, (v & 0xFFFFFFFF).to_bytes(4, 'little'))

    # --- running ---
    def call(self, addr, *args, limit=2_000_000):
        for i, a in enumerate(args[:4]):
            self.r[4 + i] = a & 0xFFFFFFFF
        for i, a in enumerate(args[4:]):
            self.w32(self.r[15] + 4 * i, a)
        self.pr, self.pc = RETURN, addr
        end = self.steps + limit
        while self.pc != RETURN:
            h = self.hooks.get(self.pc)
            if h is None and self.stub and not self.own[0] <= self.pc < self.own[1] and \
                    not (self.allow and self.allow(self)):
                h = self.stub             # shallow: a call out of the routine is noted, not run
            if h:
                h(self)
                self.pc = self.pr
                continue
            self.step()
            if self.steps > end:
                raise Limit(f'more than {limit} instructions (pc {self.pc:08X})')
        return self.r[0]

    def set_fpscr(self, v):
        if (v ^ self.fpscr) & 0x00200000:
            self.fr, self.xf = self.xf, self.fr
        self.fpscr = v & 0x003FFFFF

    def branch(self, target):
        """a delayed branch: the instruction after it runs first"""
        self.pc += 2
        self.step(slot=True)
        self.pc = target & 0xFFFFFFFF

    def step(self, slot=False):
        r, pc = self.r, self.pc
        if self.cover is not None:
            self.cover.add(pc)
        op = self.r16(pc)
        self.steps += 1
        n, m, d4, top = (op >> 8) & 15, (op >> 4) & 15, op & 15, op >> 12
        M = 0xFFFFFFFF
        nxt = pc + 2
        if top == 0xF:
            self.fpu(op, n, m, d4)
        elif top == 0x6:
            if d4 == 3: r[n] = r[m]
            elif d4 == 2: r[n] = self.r32(r[m])
            elif d4 == 0: r[n] = (self.r8(r[m]) ^ 0x80) - 0x80 & M
            elif d4 == 1: r[n] = (self.r16(r[m]) ^ 0x8000) - 0x8000 & M
            elif d4 == 6:
                v = self.r32(r[m])
                if n != m: r[m] = (r[m] + 4) & M
                r[n] = v
            elif d4 == 4:
                v = (self.r8(r[m]) ^ 0x80) - 0x80 & M
                if n != m: r[m] = (r[m] + 1) & M
                r[n] = v
            elif d4 == 5:
                v = (self.r16(r[m]) ^ 0x8000) - 0x8000 & M
                if n != m: r[m] = (r[m] + 2) & M
                r[n] = v
            elif d4 == 7: r[n] = ~r[m] & M
            elif d4 == 8: r[n] = (r[m] & 0xFFFF0000) | ((r[m] & 0xFF) << 8) | ((r[m] >> 8) & 0xFF)
            elif d4 == 9: r[n] = ((r[m] << 16) | (r[m] >> 16)) & M
            elif d4 == 0xA:
                v = -r[m] - self.t
                self.t = 1 if v < 0 else 0
                r[n] = v & M
            elif d4 == 0xB: r[n] = -r[m] & M
            elif d4 == 0xC: r[n] = r[m] & 0xFF
            elif d4 == 0xD: r[n] = r[m] & 0xFFFF
            elif d4 == 0xE: r[n] = (r[m] & 0xFF ^ 0x80) - 0x80 & M
            else: r[n] = (r[m] & 0xFFFF ^ 0x8000) - 0x8000 & M
        elif top == 0x7:
            r[n] = (r[n] + ((op & 0xFF ^ 0x80) - 0x80)) & M
        elif top == 0xE:
            r[n] = ((op & 0xFF ^ 0x80) - 0x80) & M
        elif top == 0xD:
            r[n] = self.r32((pc & ~3) + 4 + (op & 0xFF) * 4)
        elif top == 0x9:
            r[n] = (self.r16(pc + 4 + (op & 0xFF) * 2) ^ 0x8000) - 0x8000 & M
        elif top == 0x5:
            r[n] = self.r32(r[m] + d4 * 4)
        elif top == 0x1:
            self.w32(r[n] + d4 * 4, r[m])
        elif top == 0x2:
            if d4 == 2: self.w32(r[n], r[m])
            elif d4 == 0: self.w8(r[n], r[m])
            elif d4 == 1: self.w16(r[n], r[m])
            elif d4 == 6:
                v = r[m]
                r[n] = (r[n] - 4) & M
                self.w32(r[n], v)
            elif d4 == 4:
                v = r[m]
                r[n] = (r[n] - 1) & M
                self.w8(r[n], v)
            elif d4 == 5:
                v = r[m]
                r[n] = (r[n] - 2) & M
                self.w16(r[n], v)
            elif d4 == 7:
                self.q, self.m = r[n] >> 31, r[m] >> 31
                self.t = self.q ^ self.m
            elif d4 == 8: self.t = 1 if r[n] & r[m] == 0 else 0
            elif d4 == 9: r[n] &= r[m]
            elif d4 == 0xA: r[n] ^= r[m]
            elif d4 == 0xB: r[n] |= r[m]
            elif d4 == 0xC:
                x = r[n] ^ r[m]
                self.t = 1 if any((x >> s) & 0xFF == 0 for s in (0, 8, 16, 24)) else 0
            elif d4 == 0xD: r[n] = ((r[m] << 16) | (r[n] >> 16)) & M
            elif d4 == 0xE: self.macl = (r[n] & 0xFFFF) * (r[m] & 0xFFFF)
            else: self.macl = (((r[n] & 0xFFFF ^ 0x8000) - 0x8000) * ((r[m] & 0xFFFF ^ 0x8000) - 0x8000)) & M
        elif top == 0x3:
            a, b = r[n], r[m]
            if d4 == 0: self.t = 1 if a == b else 0
            elif d4 == 2: self.t = 1 if a >= b else 0
            elif d4 == 3: self.t = 1 if s32(a) >= s32(b) else 0
            elif d4 == 6: self.t = 1 if a > b else 0
            elif d4 == 7: self.t = 1 if s32(a) > s32(b) else 0
            elif d4 == 8: r[n] = (a - b) & M
            elif d4 == 0xC: r[n] = (a + b) & M
            elif d4 == 0xA:
                v = a - b - self.t
                self.t = 1 if v < 0 else 0
                r[n] = v & M
            elif d4 == 0xE:
                v = a + b + self.t
                self.t = v >> 32
                r[n] = v & M
            elif d4 == 0xB:
                v = s32(a) - s32(b)
                self.t = 1 if not -0x80000000 <= v <= 0x7FFFFFFF else 0
                r[n] = v & M
            elif d4 == 0xF:
                v = s32(a) + s32(b)
                self.t = 1 if not -0x80000000 <= v <= 0x7FFFFFFF else 0
                r[n] = v & M
            elif d4 == 5:
                v = a * b
                self.mach, self.macl = v >> 32, v & M
            elif d4 == 0xD:
                v = (s32(a) * s32(b)) & 0xFFFFFFFFFFFFFFFF
                self.mach, self.macl = v >> 32, v & M
            elif d4 == 4:      # div1, as the SH-4 manual gives it
                old_q = self.q
                self.q = a >> 31
                a = ((a << 1) | self.t) & M
                if old_q == self.m:
                    v = (a - b) & M
                    carry = 1 if v > a else 0
                else:
                    v = (a + b) & M
                    carry = 1 if v < a else 0
                self.q ^= carry ^ self.m
                self.t = 1 if self.q == self.m else 0
                r[n] = v
            else:
                raise Unsupported(f'{op:04x} at {pc:08X}')
        elif top == 0x4:
            lo = op & 0xFF
            if lo == 0x00: self.t, r[n] = r[n] >> 31, (r[n] << 1) & M
            elif lo == 0x20: self.t, r[n] = r[n] >> 31, (r[n] << 1) & M
            elif lo == 0x01: self.t, r[n] = r[n] & 1, r[n] >> 1
            elif lo == 0x21: self.t, r[n] = r[n] & 1, (s32(r[n]) >> 1) & M
            elif lo == 0x10:
                r[n] = (r[n] - 1) & M
                self.t = 1 if r[n] == 0 else 0
            elif lo == 0x11: self.t = 1 if s32(r[n]) >= 0 else 0
            elif lo == 0x15: self.t = 1 if s32(r[n]) > 0 else 0
            elif lo == 0x04: self.t, r[n] = r[n] >> 31, ((r[n] << 1) | (r[n] >> 31)) & M
            elif lo == 0x05: self.t, r[n] = r[n] & 1, ((r[n] >> 1) | (r[n] << 31)) & M
            elif lo == 0x24: self.t, r[n] = r[n] >> 31, ((r[n] << 1) | self.t) & M
            elif lo == 0x25: self.t, r[n] = r[n] & 1, (r[n] >> 1) | (self.t << 31)
            elif lo == 0x08: r[n] = (r[n] << 2) & M
            elif lo == 0x18: r[n] = (r[n] << 8) & M
            elif lo == 0x28: r[n] = (r[n] << 16) & M
            elif lo == 0x09: r[n] >>= 2
            elif lo == 0x19: r[n] >>= 8
            elif lo == 0x29: r[n] >>= 16
            elif lo == 0x0B:
                target = r[n]
                self.pr = pc + 4
                if self.trace: self.calls.append((target, r[4], r[5], r[6], r[7]))
                self.branch(target)
                return
            elif lo == 0x2B:
                self.branch(r[n])
                return
            elif lo in (0x22, 0x02, 0x12, 0x52, 0x62):
                v = {0x22: self.pr, 0x02: self.mach, 0x12: self.macl, 0x52: self.fpul, 0x62: self.fpscr}[lo]
                r[n] = (r[n] - 4) & M
                self.w32(r[n], v)
            elif lo in (0x26, 0x06, 0x16, 0x56, 0x66):
                v = self.r32(r[n])
                r[n] = (r[n] + 4) & M
                if lo == 0x26: self.pr = v
                elif lo == 0x06: self.mach = v
                elif lo == 0x16: self.macl = v
                elif lo == 0x56: self.fpul = v
                else: self.set_fpscr(v)
            elif lo == 0x2A: self.pr = r[n]
            elif lo == 0x0A: self.mach = r[n]
            elif lo == 0x1A: self.macl = r[n]
            elif lo == 0x5A: self.fpul = r[n]
            elif lo == 0x6A: self.set_fpscr(r[n])
            elif lo == 0x1E: self.gbr = r[n]
            elif lo == 0x0E:                 # ldc Rm,sr: noted, if the caller keeps a log (difftest)
                self.sr = r[n]
                self.m, self.q, self.t = (r[n] >> 9) & 1, (r[n] >> 8) & 1, r[n] & 1
                if hasattr(self, 'log'):
                    self.log.append(('ldc sr', r[n]))
            elif lo == 0x1B:
                v = self.r8(r[n])
                self.t = 1 if v == 0 else 0
                self.w8(r[n], v | 0x80)
            elif d4 == 0xC or d4 == 0xD:
                sh = s32(r[m])
                if sh >= 0: r[n] = (r[n] << (sh & 31)) & M
                elif sh & 31 == 0: r[n] = (0 if d4 == 0xD or not r[n] >> 31 else M)
                elif d4 == 0xD: r[n] >>= (-sh) & 31
                else: r[n] = (s32(r[n]) >> ((-sh) & 31)) & M
            else:
                raise Unsupported(f'{op:04x} at {pc:08X}')
        elif top == 0x8:
            sub, d8 = n, op & 0xFF
            if sub == 0x9 or sub == 0xB:
                if self.t == (1 if sub == 0x9 else 0): nxt = pc + 4 + ((d8 ^ 0x80) - 0x80) * 2
            elif sub == 0xD or sub == 0xF:
                if self.t == (1 if sub == 0xD else 0):
                    self.branch(pc + 4 + ((d8 ^ 0x80) - 0x80) * 2)
                    return
            elif sub == 0x0: self.w8(r[m] + d4, r[0])
            elif sub == 0x1: self.w16(r[m] + d4 * 2, r[0])
            elif sub == 0x4: r[0] = (self.r8(r[m] + d4) ^ 0x80) - 0x80 & M
            elif sub == 0x5: r[0] = (self.r16(r[m] + d4 * 2) ^ 0x8000) - 0x8000 & M
            elif sub == 0x8: self.t = 1 if r[0] == ((d8 ^ 0x80) - 0x80) & M else 0
            else: raise Unsupported(f'{op:04x} at {pc:08X}')
        elif top == 0xA or top == 0xB:
            target = pc + 4 + ((op & 0xFFF ^ 0x800) - 0x800) * 2
            if top == 0xB:
                self.pr = pc + 4
                if self.trace: self.calls.append((target, r[4], r[5], r[6], r[7]))
            self.branch(target)
            return
        elif top == 0xC:
            sub, d8 = n, op & 0xFF
            if sub == 7: r[0] = ((pc & ~3) + 4 + d8 * 4) & M
            elif sub == 8: self.t = 1 if r[0] & d8 == 0 else 0
            elif sub == 9: r[0] &= d8
            elif sub == 0xA: r[0] ^= d8
            elif sub == 0xB: r[0] |= d8
            elif sub == 0: self.w8(self.gbr + d8, r[0])
            elif sub == 1: self.w16(self.gbr + d8 * 2, r[0])
            elif sub == 2: self.w32(self.gbr + d8 * 4, r[0])
            elif sub == 4: r[0] = (self.r8(self.gbr + d8) ^ 0x80) - 0x80 & M
            elif sub == 5: r[0] = (self.r16(self.gbr + d8 * 2) ^ 0x8000) - 0x8000 & M
            elif sub == 6: r[0] = self.r32(self.gbr + d8 * 4)
            else: raise Unsupported(f'{op:04x} at {pc:08X}')
        elif top == 0x0:
            if d4 == 0xC: r[n] = (self.r8(r[0] + r[m]) ^ 0x80) - 0x80 & M
            elif d4 == 0xD: r[n] = (self.r16(r[0] + r[m]) ^ 0x8000) - 0x8000 & M
            elif d4 == 0xE: r[n] = self.r32(r[0] + r[m])
            elif d4 == 4: self.w8(r[0] + r[n], r[m])
            elif d4 == 5: self.w16(r[0] + r[n], r[m])
            elif d4 == 6: self.w32(r[0] + r[n], r[m])
            elif d4 == 7: self.macl = (r[n] * r[m]) & M
            elif op == 0x000B:
                self.branch(self.pr)
                return
            elif op == 0x0009: pass
            elif op == 0x0008: self.t = 0
            elif op == 0x0018: self.t = 1
            elif op == 0x0019: self.q = self.m = self.t = 0
            elif op == 0x0028: self.mach = self.macl = 0
            elif op & 0xF0FF == 0x0029: r[n] = self.t
            elif op & 0xF0FF == 0x000A: r[n] = self.mach
            elif op & 0xF0FF == 0x001A: r[n] = self.macl
            elif op & 0xF0FF == 0x002A: r[n] = self.pr
            elif op & 0xF0FF == 0x005A: r[n] = self.fpul
            elif op & 0xF0FF == 0x006A: r[n] = self.fpscr
            elif op & 0xF0FF == 0x0012: r[n] = self.gbr
            elif op & 0xF0FF == 0x0002:      # stc sr,Rn (Sega's set_imask, get_imask)
                r[n] = (self.sr & ~0x301) | self.m << 9 | self.q << 8 | self.t
            elif op & 0xF0FF == 0x0023:
                self.branch(pc + 4 + r[n])
                return
            elif op & 0xF0FF == 0x0003:
                self.pr = pc + 4
                target = (pc + 4 + r[n]) & M
                if self.trace: self.calls.append((target, r[4], r[5], r[6], r[7]))
                self.branch(target)
                return
            elif op & 0xF00F == 0x0003: pass      # pref, ocbi ...: nothing to do
            else: raise Unsupported(f'{op:04x} at {pc:08X}')
        else:
            raise Unsupported(f'{op:04x} at {pc:08X}')
        if not slot:
            self.pc = nxt

    def fpu(self, op, n, m, d4):
        fr, r = self.fr, self.r
        sz = self.fpscr & 0x00100000
        if self.fpscr & 0x00080000 and (d4 in (0, 1, 2, 3, 4, 5, 0xE) or (d4 == 0xD and m in (2, 3, 6))):
            raise Unsupported(f'double-precision {op:04x} at {self.pc:08X}')
        if d4 <= 5:
            a, b = b2f(fr[n]), b2f(fr[m])
            if d4 == 0: fr[n] = f2b(a + b)
            elif d4 == 1: fr[n] = f2b(a - b)
            elif d4 == 2: fr[n] = f2b(a * b)
            elif d4 == 3:
                if b != 0: fr[n] = f2b(a / b)
                elif a == 0 or a != a: fr[n] = 0x7FC00000
                else: fr[n] = 0x7F800000 | ((fr[n] ^ fr[m]) & 0x80000000)
            elif d4 == 4: self.t = 1 if a == b else 0
            else: self.t = 1 if a > b else 0
            return
        if d4 == 0xE:
            prod = b2f(fr[0]) * b2f(fr[m])
            if self.fmac_rounds:          # as fmul then fadd would: the product rounded to single first
                prod = b2f(f2b(prod))
            fr[n] = f2b(prod + b2f(fr[n]))
            return
        if d4 != 0xD:           # the moves
            if not sz:
                if d4 == 0xC: fr[n] = fr[m]
                elif d4 == 8: fr[n] = self.r32(r[m])
                elif d4 == 9:
                    fr[n] = self.r32(r[m])
                    r[m] = (r[m] + 4) & 0xFFFFFFFF
                elif d4 == 6: fr[n] = self.r32(r[0] + r[m])
                elif d4 == 0xA: self.w32(r[n], fr[m])
                elif d4 == 0xB:
                    r[n] = (r[n] - 4) & 0xFFFFFFFF
                    self.w32(r[n], fr[m])
                elif d4 == 7: self.w32(r[0] + r[n], fr[m])
                return
            # pairs: an odd register number names the other bank's pair
            def bank(x):
                return (self.xf, x & 14) if x & 1 else (fr, x)
            if d4 == 0xC:
                (bn, i), (bm, j) = bank(n), bank(m)
                bn[i], bn[i + 1] = bm[j], bm[j + 1]
            elif d4 in (8, 9, 6):
                a = r[m] if d4 != 6 else r[0] + r[m]
                bn, i = bank(n)
                bn[i], bn[i + 1] = self.r32(a), self.r32(a + 4)
                if d4 == 9: r[m] = (r[m] + 8) & 0xFFFFFFFF
            else:
                bm, j = bank(m)
                if d4 == 0xB: r[n] = (r[n] - 8) & 0xFFFFFFFF
                a = r[n] if d4 != 7 else r[0] + r[n]
                self.w32(a, bm[j])
                self.w32(a + 4, bm[j + 1])
            return
        if op == 0xF3FD:
            self.fpscr ^= 0x00100000
        elif op == 0xFBFD:
            self.set_fpscr(self.fpscr ^ 0x00200000)
        elif m == 0: fr[n] = self.fpul
        elif m == 1: self.fpul = fr[n]
        elif m == 2: fr[n] = f2b(float(s32(self.fpul)))
        elif m == 3:
            x = b2f(fr[n])
            self.fpul = 0x80000000 if x != x else 0x7FFFFFFF if x >= 2147483648.0 else 0x80000000 if x <= -2147483648.0 else int(x) & 0xFFFFFFFF
        elif m == 4: fr[n] ^= 0x80000000
        elif m == 5: fr[n] &= 0x7FFFFFFF
        elif m == 6: fr[n] = f2b(math.sqrt(b2f(fr[n]))) if b2f(fr[n]) >= 0 else 0x7FC00000
        elif m == 7: fr[n] = _FPU.h_fsrra(fr[n], self.fpscr)          # fsrra: the hardware's (third_party/sh4_fpu)
        elif m == 8: fr[n] = 0
        elif m == 9: fr[n] = 0x3F800000
        elif m == 0xE:
            i, j = n & 12, (n & 3) << 2                                 # fipr FVm,FVn: FVn[3] = FVm . FVn (the hardware's)
            fr[i + 3] = _FPU.h_fipr(_A4(*fr[j:j + 4]), _A4(*fr[i:i + 4]), self.fpscr, fr[i + 3])
        elif m == 0xF and n & 3 == 1:
            i = n & 12                                                  # ftrv XMTRX,FVn (the hardware's)
            v = _A4(*fr[i:i + 4])
            _FPU.h_ftrv(_A16(*self.xf), v, self.fpscr)
            fr[i:i + 4] = list(v)
        elif m == 0xF and n & 1 == 0:
            s, c = ctypes.c_uint32(), ctypes.c_uint32()                 # fsca FPUL,DRn (the hardware's table and cubic)
            _FPU.h_fsca(self.fpul, self.fpscr, ctypes.byref(s), ctypes.byref(c))
            fr[n], fr[n + 1] = s.value, c.value
        else:
            raise Unsupported(f'{op:04x} at {self.pc:08X}')

"""lst.py ADDR [ADDR...] [-c] : a game routine's listing, for writing its C: each instruction with the constant a
pc-relative load fetches (as a name, a float or a number), branch targets as labels, the pool left out.
With -c, Ghidra's C for the routine first (work/ghidra_out). ADDR is hex or a name from the names files.
"""
import re
import struct
import sys
from pathlib import Path

import capstone

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import prog  # noqa: E402

BASE = 0x8C020000
b = prog.IMAGE.read_bytes()
md = capstone.Cs(capstone.CS_ARCH_SH, capstone.CS_MODE_SH4 | capstone.CS_MODE_LITTLE_ENDIAN)
names, by_addr = {}, {}
for f in [*prog.NAMES, *sorted((prog.MATCH / 'names').glob('*.tsv'))]:
    for line in f.read_text().splitlines():
        p = line.split('\t')
        if not line.startswith('#') and len(p) >= 2:
            try:
                names[p[1]] = int(p[0], 16)
                by_addr[int(p[0], 16)] = p[1]
            except ValueError:
                pass
funcs = {}
for line in (prog.GHIDRA / 'functions.tsv').read_text().splitlines():
    if not line.startswith('#'):
        a, s, n = line.split('\t')[:3]
        funcs[int(a, 16)] = (int(s), n)
starts = sorted(funcs)


def w16(a):
    return struct.unpack_from('<H', b, a - BASE)[0]


def w32(a):
    return struct.unpack_from('<I', b, a - BASE)[0]


def sext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def value(v):
    if v in by_addr:
        return by_addr[v]
    if v in funcs:
        return funcs[v][1]
    if 0x8C000000 <= v < 0x8E000000:
        return f'{v:08X}'
    f = struct.unpack('<f', struct.pack('<I', v))[0]
    if v > 0xFFFF and 1e-6 < abs(f) < 1e9:
        return f'{v:#x} ({f:g}f)'
    return f'{v:#x}' if v < 0x80000000 else f'{v:#x} ({v - (1 << 32)})'


def fpu(op):
    """the SH-4 FPU instructions, which capstone leaves as .word (single precision, FPSCR.SZ = 0)"""
    n, m, lo = (op >> 8) & 15, (op >> 4) & 15, op & 15
    if op >> 12 == 0xF:
        two = {0: 'fadd', 1: 'fsub', 2: 'fmul', 3: 'fdiv', 4: 'fcmp/eq', 5: 'fcmp/gt', 0xC: 'fmov'}
        if lo in two:
            return f'{two[lo]} fr{m},fr{n}'
        mem = {6: f'fmov.s @(r0,r{m}),fr{n}', 7: f'fmov.s fr{m},@(r0,r{n})', 8: f'fmov.s @r{m},fr{n}',
               9: f'fmov.s @r{m}+,fr{n}', 0xA: f'fmov.s fr{m},@r{n}', 0xB: f'fmov.s fr{m},@-r{n}',
               0xE: f'fmac fr0,fr{m},fr{n}'}
        if lo in mem:
            return mem[lo]
        if op == 0xF3FD:
            return 'fschg'
        if op == 0xFBFD:
            return 'frchg'
        one = {0: f'fsts fpul,fr{n}', 1: f'flds fr{n},fpul', 2: f'float fpul,fr{n}', 3: f'ftrc fr{n},fpul',
               4: f'fneg fr{n}', 5: f'fabs fr{n}', 6: f'fsqrt fr{n}', 7: f'fsrra fr{n}', 8: f'fldi0 fr{n}',
               9: f'fldi1 fr{n}', 0xE: f'fipr fv{m & 12},fv{n & 12}' if True else '',
               0xF: (f'ftrv xmtrx,fv{n & 12}' if n & 3 == 1 else f'fsca fpul,dr{n & 14}')}
        if lo == 0xD and m in one:
            return one[m]
    sys_ = {0x405A: f'lds r{n},fpul', 0x005A: f'sts fpul,r{n}', 0x406A: f'lds r{n},fpscr', 0x006A: f'sts fpscr,r{n}',
            0x4056: f'lds.l @r{n}+,fpul', 0x4052: f'sts.l fpul,@-r{n}', 0x4066: f'lds.l @r{n}+,fpscr',
            0x4062: f'sts.l fpscr,@-r{n}'}
    return sys_.get(op & 0xF0FF)


def listing(start):
    end = next((s for s in starts if s > start), start + 0x400)
    pool, targets, pc = set(), set(), start
    while pc < end:          # first pass: pool words and branch targets
        if pc in pool:
            pc += 2
            continue
        op = w16(pc)
        if op & 0xF000 == 0xD000 or op & 0xFF00 == 0xC700:
            a = (pc & ~3) + 4 + (op & 0xFF) * 4
            pool.update((a, a + 2))
        elif op & 0xF000 == 0x9000:
            pool.add(pc + 4 + (op & 0xFF) * 2)
        elif op & 0xF500 == 0x8100 and op & 0xF900 == 0x8900:
            targets.add(pc + 4 + sext(op & 0xFF, 8) * 2)
        elif op & 0xE000 == 0xA000:
            targets.add(pc + 4 + sext(op & 0xFFF, 12) * 2)
        pc += 2
    print(f'; {start:08X} {funcs.get(start, (0, by_addr.get(start, "?")))[1]}')
    pc = start
    while pc < end:
        if pc in pool:
            pc += 2
            continue
        op = w16(pc)
        if pc in targets:
            print(f'L{pc & 0xFFFF:04X}:')
        ins = next(md.disasm(b[pc - BASE:pc - BASE + 2], pc), None)
        text = fpu(op) or (f'{ins.mnemonic} {ins.op_str}' if ins else f'.word {op:#06x}')
        note = ''
        if op & 0xF000 == 0xD000:
            v = w32((pc & ~3) + 4 + (op & 0xFF) * 4)
            text, note = f'mov.l #{value(v)},r{(op >> 8) & 15}', ''
        elif op & 0xF000 == 0x9000:
            v = sext(w16(pc + 4 + (op & 0xFF) * 2), 16)
            text = f'mov.w #{v:#x},r{(op >> 8) & 15}'
        elif op & 0xFF00 == 0xC700:
            a = (pc & ~3) + 4 + (op & 0xFF) * 4
            text = f'mova {a:08X},r0   ; = {value(w32(a))}'
        elif ins and ins.mnemonic in ('bt', 'bf', 'bt/s', 'bf/s', 'bra', 'bsr'):
            t = int(ins.op_str, 16)
            text = f'{ins.mnemonic} ' + (f'L{t & 0xFFFF:04X}' if start <= t < end else value(t))
        print(f'  {pc:08X} {op:04x}  {text}{note}')
        pc += 2


def ghidra_c(addr):
    tag = f'/* {addr:08X} '
    for f in sorted((prog.GHIDRA).glob('decomp_*.c')):
        t = f.read_text()
        i = t.find(tag)
        if i >= 0:
            j = t.find('\n/* 8C', i + 10)
            print(re.sub(r'\n{3,}', '\n\n', t[i:j if j > 0 else None]).rstrip())
            return


for arg in sys.argv[1:]:
    if arg == '-c':
        continue
    addr = names[arg] if arg in names else int(arg, 16)
    if '-c' in sys.argv:
        ghidra_c(addr)
    listing(addr)
    print()

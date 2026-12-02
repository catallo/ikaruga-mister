"""difftest.py [--selftest] [NAME...] : run the game's routine and ours on the same inputs and compare.

For each routine that has a test in match/tests/*.py (and is in match/src): CALLS times, with a new seed each time,
the same memory is set up twice (the program's image, the test's arguments), the game's routine is run in one and
our compiled routine (laid in at a spare address, its relocations filled in from the names files, so what it
calls is the game's own code) in the other, in tools/sh4.py's interpreter. Then every byte of memory must be the
same in both, apart from the dead stack, and so must the returned value if the test names one. syMalloc and
syFree are replaced by a simple allocator, whose calls must also be the same.

A test may be shallow (t.shallow = True), for a routine whose callees cannot run here (they need the hardware,
files, the running game): then nothing the routine calls is run. Each call is noted with its arguments, as
SIGS in match/tests/*.py gives them for that callee ('ipf>i': an integer, a pointer and a float in, an integer
back), and gets a made-up result; the two lists of calls must be the same, and memory as before.

On the last five calls, the first, second ... fifth syMalloc of the call returns 0 (in both runs alike), so that
the routines' "no memory" paths run too.

Coverage: every instruction of the game's routine must run in one of the 25 calls, or the result is NOT COVERED
(a fail). A test file may accept gaps by name, with the reason: UNREACHED = {'routine': 'syMalloc never fails
here'}.

Written: match/tests.tsv, one line a routine: "same on N calls", or what differed first. When the game's routine
has fmac and something differs, both are run again with fmac's product rounded to single before the add, as our
compiler's fmul and fadd round it; if they then agree to the bit, the result says so, with the unrounded
difference (it is real: the game's own compiler would not have it).
Exit 1 if any routine differs.  --selftest checks the interpreter itself against routines whose results are known.
"""
import importlib.util
import os
import random
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import matchcheck as mc  # noqa: E402
import sh4  # noqa: E402

# DIFFTEST_JUNK (a sweep, not the check; match/tests.tsv is not written): 1: the work task_create's recorder returns is
# filled with junk as it is called (match/tests/model.py); zeros: also every buffer a test gives as all zeros is junk
JUNK = os.environ.get('DIFFTEST_JUNK', '')

CALLS = 25
BASE = 0x8C020000
# where the tests keep their own things: all free in the program's image and in the game's snapshots
SCRATCH, ARENA, HEAP, STACK = 0x8CE00000, 0x8CD00000, 0x8CA00000, 0x8CFF0000
names = mc.load_names()
funcs = mc.load_functions()


class F:
    """a float argument"""
    def __init__(self, x):
        self.x = x


class T:
    """what a test in match/tests/*.py is given: makes the arguments, in memory at ARENA"""
    def __init__(self, seed):
        self.rng = random.Random(seed)
        self.mem = bytearray()
        self.pokes = []            # (address, 32-bit value): the program's own variables, set before the call
        self.ret = None            # 'r0' or 'fr0': compare the returned value too
        self.base = None           # the RAM to start from: the program's image, or a snapshot (t.snapshot)
        self.shallow = False       # True: what the routine calls is not run, only noted with its arguments
                                   # (SIGS in match/tests/*.py gives each callee's), for routines whose callees
                                   # need the hardware or the running game

    def _put(self, data):
        while len(self.mem) % 4:
            self.mem.append(0)
        a = ARENA + len(self.mem)
        if JUNK == 'zeros' and len(data) >= 16 and not any(data):
            # the sweep: a buffer a test gives as zeros is junk instead, the same in both runs: a store of 0 the
            # game makes and ours leaves out shows (a test that needs its zeros loses its cover or differs for no
            # fault of the source: each result is to be looked at)
            j = random.Random(len(self.mem) * 65537 + len(data))
            data = bytes(j.getrandbits(8) for _ in range(len(data)))
        self.mem += data
        return a

    def u32(self, lo, hi):
        return self.rng.randint(lo, hi)

    def f(self, lo=-100.0, hi=100.0):
        return F(self.rng.uniform(lo, hi))

    def floats(self, n, lo=-100.0, hi=100.0):
        return self._put(b''.join(struct.pack('<f', self.rng.uniform(lo, hi)) for _ in range(n)))

    def rising(self, n, lo=0.5, hi=20.0):
        """n floats, each more than the one before"""
        x, out = 0.0, []
        for _ in range(n):
            out.append(struct.pack('<f', x))
            x += self.rng.uniform(lo, hi)
        return self._put(b''.join(out))

    def words(self, values):
        return self._put(b''.join(struct.pack('<I', v & 0xFFFFFFFF) for v in values))

    def buf(self, n):
        """n bytes of junk for the routine to fill in (the same junk in both runs)"""
        return self._put(bytes(self.rng.randrange(256) for _ in range(n)))

    def bytes(self, data):
        return self._put(data)

    def values(self, xs):
        return self._put(b''.join(struct.pack('<f', x) for x in xs))

    def snapshot(self, name):
        """start from the game's RAM at a moment of play instead of the bare program; returns the Snapshot, to
        find things in (snap.tasks(UPDATE), snap.r32(addr))"""
        snap = Snapshot(name)
        self.base = snap.ram
        return snap

    def poke32(self, addr, value):
        self.pokes.append((addr, value & 0xFFFFFFFF))

    def poke8(self, addr, value):
        self.pokes.append((addr, ('b', value & 0xFF)))

    def pokef(self, addr, x):
        self.pokes.append((addr, sh4.f2b(x)))


def image():
    ram = bytearray(sh4.RAM_SIZE)
    prog = mc.prog.IMAGE.read_bytes()
    ram[0x20000:0x20000 + len(prog)] = prog
    return bytes(ram)


_snaps = {}


class Snapshot:
    """the game's RAM as it was at some moment of play (work/ram/NAME.bin, taken by tools/fc_play.py's dump)"""

    def __init__(self, name):
        if name not in _snaps:
            data = (ROOT / 'work/ram' / (name + '.bin')).read_bytes()
            _snaps[name] = data + bytes(sh4.RAM_SIZE - len(data))
        self.name, self.ram = name, _snaps[name]

    def r32(self, a):
        return struct.unpack_from('<I', self.ram, a - 0x8C000000)[0]

    def r8(self, a):
        return self.ram[a - 0x8C000000]

    def rf(self, a):
        return struct.unpack_from('<f', self.ram, a - 0x8C000000)[0]

    def bytes(self, a, n):
        return self.ram[a - 0x8C000000:a - 0x8C000000 + n]

    def tasks(self, update=None, lists=range(7)):
        """the work of each live task (of the lists given), or only of those with this update routine"""
        out = []
        for l in lists:
            t, n = self.r32(0x8C174E58 + 8 * l), 0
            while t and n < 4000:
                if update is None or self.r32(t + 4) == update:
                    out.append(t + 0x18)
                t = self.r32(t + 0x14)
                n += 1
        return out


def machine(mem):
    cpu = sh4.CPU(mem)
    cpu.r[15] = STACK
    # the stack below holds junk (the same in both runs), as a frame's locals do on the board: a local our C reads
    # before it sets it shows, which zeros would hide
    mem.write(STACK - 0x2000 - 0x8C000000, random.Random(SEED[0] * 7 + 3).randbytes(0x2000))
    cpu.heap, cpu.log, cpu.mallocs = HEAP, [], 0

    def malloc(c):
        size = c.r[4]
        c.log.append(('syMalloc', size))
        c.mallocs += 1
        if c.mallocs == FAIL_MALLOC[0]:     # on the last runs one allocation fails, the same in both runs
            c.r[0] = 0
            return
        c.r[0] = c.heap
        # the board's syMalloc does not clear what it gives: junk there (the same in both runs), so a store the
        # routine leaves out shows, which zeros would hide (up to 64 KB: the rest of a big buffer stays as it is)
        n = min((size + 31) & ~31, 0x10000)
        c.mem.write(c.heap - 0x8C000000, random.Random(SEED[0] * 131 + c.mallocs).randbytes(n))
        c.heap += (size + 31) & ~31

    def free(c):
        c.log.append(('syFree', c.r[4]))
    cpu.hooks[names['syMalloc']] = malloc
    cpu.hooks[names['syFree']] = free
    return cpu


class NoSig(Exception):
    pass


by_addr = {}
for _n, _a in names.items():
    by_addr.setdefault(_a, []).append(_n)
SIGS = {}                   # the signatures in force for the test being run: common.py's, then its file's
COMMON_SIGS, FILE_SIGS = {}, {}
STUB_MEM = 0x8CB00000
SEED = [0]                  # the run's seed, for stub()
FAIL_MALLOC = [0]           # which syMalloc call of the run returns 0 (0: none): the 1st to 5th on the last 5 runs       # what a stubbed call that returns a pointer returns: 0x400 bytes of zeros each


def stub(c):
    """a call out of the routine under a shallow test: note it with its arguments, give back something"""
    keys = by_addr.get(c.pc, []) + [f'FUN_{c.pc:08x}']
    sig = next((SIGS[k] for k in keys if k in SIGS), None)
    if sig is None:
        raise NoSig(f'no signature in SIGS (match/tests/*.py) for {keys[0]}')
    args, ret = (sig.split('>') + [''])[:2]
    ni = nf = 0
    note = [keys[0]]
    for k in re.findall(r'b\d+|[ipfch-]', args):
        if k == 'f':
            note.append(c.fr[4 + nf])
            nf += 1
            continue
        if k == '-':                        # an integer argument not to note: its register (or stack word) is passed over
            ni += 1
            continue
        v = c.r[4 + ni] if ni < 4 else c.r32(c.r[15] + 4 * (ni - 4))
        ni += 1
        if k[0] == 'b':                     # a pointer to that many bytes: what it points to is noted
            try:
                v = c.mem.read(c._o(v, int(k[1:])), int(k[1:])).hex()
            except sh4.Hardware:
                v = f'bad pointer {v:#x}'
        elif k in 'ch':                     # a byte or halfword: the bits above are the caller's leftovers
            v &= 0xFF if k == 'c' else 0xFFFF
        elif k == 'p' and STACK - 0x10000 <= v < STACK + 0x100:
            v = 'stack'                     # a local of the routine: where it is in the frame is its own affair
        note.append(v)
    c.log.append(tuple(note))
    n = len(c.log) + 97 * SEED[0]          # the results change with the call and the run's seed, so that over
    if ret == 'p':                          # 25 runs a routine sees each of 0..3 from its first callee
        c.r[0] = STUB_MEM + 0x400 * (n % 64)
    elif ret == 'i':
        c.r[0] = (n * 2654435761 >> 7) & 3
    elif ret == 'f':
        c.fr[0] = sh4.f2b(((n * 7919) % 2000 - 1000) / 8.0)
    else:
        c.r[0] = 0xDEAD0000 + n       # a void routine leaves anything: so must not be used


def recorder_code(c):
    """in a shallow run, the code that runs all the same: the test's own memory (its _Calls recorders) and a
    callee replaced by one (its first words the jump _Calls.replace writes: mov.l @(4,pc),r0; jmp @r0)"""
    if ARENA <= c.pc < ARENA + 0x100000:
        return True
    for base in (c.pc, c.pc - 2, c.pc - 4):         # the jump's mov.l, its jmp, its delay slot
        try:
            if c.mem.read(c._o(base, 4), 4) == b'\x01\xd0\x2b\x40':
                target = c.r32((base & ~3) + 8)      # mov.l @(4,pc): the literal 8 bytes past base & ~3
                if ARENA <= target < ARENA + 0x100000:
                    return True
        except sh4.Hardware:
            pass
    return False


def run(mem, addr, args, fmac_rounds=False, own=None, cover=None, devices=None):
    cpu = machine(mem)
    cpu.cover = cover
    if devices is not None:     # the test's hardware registers, a fresh copy for each run (lists are read in turn)
        cpu.devices = {k & 0x1FFFFFFF: (list(v) if isinstance(v, list) else v) for k, v in devices.items()}
    cpu.fmac_rounds = fmac_rounds
    if own:
        cpu.stub, cpu.own = stub, own
        cpu.allow = recorder_code
    ints, nf = [], 4
    for a in args:
        if isinstance(a, F):
            cpu.fr[nf] = sh4.f2b(a.x)
            nf += 1
        else:
            ints.append(a)
    cpu.r[15] -= 4 * max(0, len(ints) - 4)
    cpu.call(addr, *ints)
    return cpu


def compare(name, test, addr, code, base, has_fmac, fmac_rounds=False, cover=None):
    calls = getattr(test, 'calls', CALLS)     # a test may ask for more calls (a big state machine: one per case)
    for seed in range(calls):
        t = T(seed * 7919 + len(name))
        SEED[0] = seed
        FAIL_MALLOC[0] = seed - (calls - 6) if seed >= calls - 5 else 0
        args = test(t)
        start = t.base if t.base is not None else base
        mems = []
        for _ in range(2):
            mem = sh4.Mem(start)
            mem.write(SCRATCH - 0x8C000000, code)
            mem.write(ARENA - 0x8C000000, bytes(t.mem))
            for where, value in t.pokes:
                if isinstance(value, tuple):
                    mem.write(where - 0x8C000000, bytes([value[1]]))
                else:
                    mem.write(where - 0x8C000000, struct.pack('<I', value))
            mems.append(mem)
        nxt = next((x for x in sorted(funcs) if x > addr), addr + 0x1000)
        out = []
        for mem, at, own, cov in ((mems[0], addr, (addr, nxt), cover),
                                  (mems[1], SCRATCH, (SCRATCH, SCRATCH + len(code)), None)):
            try:
                out.append(run(mem, at, args, fmac_rounds, own if t.shallow else None, cov,
                               getattr(t, 'devices', None)))
            except sh4.Hardware as e:
                out.append(e)                   # a bad address: the same in both runs is the same behaviour
            except (sh4.Unsupported, sh4.Limit, struct.error, NoSig) as e:
                return f'error: {type(e).__name__} {e}'
        a, b = out
        if not isinstance(a, Exception) and not isinstance(b, Exception) and a.dev_writes != b.dev_writes:
            return (f'DIFFERS (call {seed}): the hardware registers written: the game {a.dev_writes[:6]}, '
                    f'ours {b.dev_writes[:6]}')
        if isinstance(a, Exception) or isinstance(b, Exception):
            fa, fb = (str(x).split()[0] if isinstance(x, Exception) else None for x in (a, b))
            if fa is not None and fa == fb:
                continue                        # both touched the same bad address (the game's own bug)
            if isinstance(a, Exception) and fb is None:
                return f'error: Hardware {a} (the game\'s routine; ours did not)'
            return f'DIFFERS (call {seed}): ours touched a bad address, {b}' if fb else f'error: Hardware {a}'
        why = None
        if a.log != b.log:
            k = next((i for i, (x, y) in enumerate(zip(a.log, b.log)) if x != y), min(len(a.log), len(b.log)))
            show = lambda l: (l[k][0] + '(' + ', '.join(v if isinstance(v, str) else f'{v:#x}' for v in l[k][1:]) + ')') if k < len(l) else 'no more'
            why = f'call {k + 1} of the routine: the game {show(a.log)}, ours {show(b.log)}'
        elif t.ret == 'r0' and a.r[0] != b.r[0]:
            why = f'returns {a.r[0]:#x}, ours {b.r[0]:#x}'
        elif t.ret == 'fr0' and a.fr[0] != b.fr[0]:
            why = f'returns {sh4.b2f(a.fr[0])!r}, ours {sh4.b2f(b.fr[0])!r}'
        else:
            skip = range((STACK - 0x8C010000) >> 12, (STACK - 0x8C000000 + 0x1000) >> 12)      # the dead stack
            for k in sorted(set(mems[0].pages) | set(mems[1].pages)):
                if k in skip:
                    continue
                pa, pb = (m.pages.get(k) or start[k << 12:(k + 1) << 12] for m in mems)
                if pa != pb:
                    o = next(o for o in range(0, 0x1000, 4) if pa[o:o + 4] != pb[o:o + 4])
                    xi, yi = struct.unpack_from('<I', pa, o)[0], struct.unpack_from('<I', pb, o)[0]
                    why = (f'at {0x8C000000 + (k << 12) + o:08X} the game leaves {xi:08X} ({sh4.b2f(xi):g}), '
                           f'ours {yi:08X} ({sh4.b2f(yi):g})')
                    break
        if why:
            if has_fmac and not fmac_rounds:
                # the game's fmac does not round its product; ours is fmul and fadd, which do. Run both again
                # with fmac rounding as those do: then they must agree to the bit
                again = compare(name, test, addr, code, base, has_fmac, True, cover)
                if again.startswith('same'):
                    return again + ", fmac's product rounded as our fmul's is (unrounded: " + why + ')'
            return f'DIFFERS (call {seed}): {why}'
    return f'same on {calls} calls' + (' (calls noted, not run)' if t.shallow else '')


def switch_targets(pc, op, addr, end):
    """a switch's cases: for `mova T,r0; mov.l @(r0,rN),r0; jmp @r0` the table at T of case addresses; for
    `mova T,r0; mov.w @(r0,rN),r0; braf r0` the table of offsets from the braf's pc + 4. The table ends where
    its first case begins (the compiler puts it before them) or at an entry that leaves the routine."""
    def h(a):
        return struct.unpack_from('<H', mc.game, a - BASE)[0]
    if op & 0xF0FF == 0x402B and op >> 8 & 15 == 0:            # jmp @r0
        load, size = 0x000E, 4
    elif op & 0xF0FF == 0x0023 and op >> 8 & 15 == 0:          # braf r0
        load, size = 0x000D, 2
    else:
        return []
    for back in (2, 4, 6):                                      # the load just before, the mova before it
        if h(pc - back) & 0xF00F == load and h(pc - back) >> 8 & 15 == 0:
            mova = pc - back - 2
            if h(mova) & 0xFF00 == 0xC700:
                break
    else:
        return []
    table = (mova & ~3) + 4 + (h(mova) & 0xFF) * 4
    out, k = [], 0
    while k < 512:
        at = table + size * k
        if out and at >= min(out):
            break
        if size == 4:
            target = struct.unpack_from('<I', mc.game, at - BASE)[0]
        else:
            v = h(at)
            target = pc + 4 + (v - 0x10000 if v & 0x8000 else v)
        if not (addr <= target < end) or target & 1:
            break
        out.append(target)
        k += 1
    return out


def reach(addr, end):
    """the instructions of the game's routine at addr that some path reaches (its pools left out)"""
    seen, work = set(), [addr]
    while work:
        pc = work.pop()
        while addr <= pc < end and pc not in seen:
            op = struct.unpack_from('<H', mc.game, pc - BASE)[0]
            seen.add(pc)
            b = mc.branch(op, pc)
            if b is None:
                pc += 2
                continue
            kind, target, delayed = b
            if delayed:
                seen.add(pc + 2)
            if kind in ('bt', 'bf', 'bra') and target is not None and addr <= target < end:
                work.append(target)
            if kind in ('jmp', 'braf'):
                work.extend(switch_targets(pc, op, addr, end))
            if kind in ('bra', 'rts', 'jmp', 'braf'):
                break
            pc += 4 if delayed else 2
    return seen


def check_one(name, code, relocs, linker, test, base, unreached=None):
    """our routine (from an object) run against the game's: the result line"""
    linked, missing = bytearray(code), [s for _, _, s, _ in relocs if s != name and linker.resolve(s) is None]
    if missing or name not in names:
        return 'error: not named: ' + ', '.join(missing or [name])
    for off, _, sym, addend in relocs:
        # a reference to the routine itself (a switch's jump table) goes to where ours is laid
        at = SCRATCH if sym == name else linker.resolve(sym)
        struct.pack_into('<I', linked, off, (at + addend) & 0xFFFFFFFF)
    addr = names[name]
    a = addr - BASE
    g = mc.game[a:a + funcs.get(addr, len(code))]
    has_fmac = any(g[i + 1] >> 4 == 0xF and g[i] & 15 == 0xE for i in range(0, len(g) - 1, 2))
    SIGS.clear()
    SIGS.update(COMMON_SIGS)
    SIGS.update(FILE_SIGS.get(name, {}))
    cover = set()
    result = compare(name, test, addr, bytes(linked), base, has_fmac, cover=cover)
    if not result.startswith('same'):
        return result
    # coverage: every instruction of the game's routine must have run in one of the calls
    nxt = next((x for x in sorted(funcs) if x > addr), addr + 0x1000)
    insns = reach(addr, nxt)
    left = sorted(insns - cover)
    if not left:
        return result
    where = ', '.join(f'{x:08X}' for x in left[:4]) + (' ...' if len(left) > 4 else '')
    if unreached and name in unreached:
        return f'{result}; {len(left)} of {len(insns)} instructions never run ({where}), accepted: {unreached[name]}'
    return (f'NOT COVERED: {len(left)} of {len(insns)} instructions of the game\'s routine never run ({where}); '
            f'make the test reach them, or name the reason in UNREACHED (match/GUIDE.md)')


def load_tests(only=None):
    """{routine: test function}, {routine: accepted reason for instructions left unrun}"""
    sys.path.insert(0, str(mc.prog.MATCH / 'tests'))
    if mc.prog.TEST:
        sys.path.insert(1, str(ROOT / 'match/tests'))       # (the game's tests' helpers: common.py, model.py)
    tests, unreached = {}, {}
    files = sorted(mc.kept((mc.prog.MATCH / 'tests').glob('*.py')), key=lambda f: f.stem != 'common')   # common first
    for f in files:
        if only and f.stem not in ('common', Path(only).stem):
            continue
        spec = importlib.util.spec_from_file_location('tests_' + f.stem, f)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        if f.stem == 'common':
            COMMON_SIGS.update(getattr(mod, 'SIGS', {}))
            continue
        unreached.update(getattr(mod, 'UNREACHED', {}))
        own = dict(getattr(mod, 'SIGS', {}))           # a file's signatures serve its own tests only
        for k, v in vars(mod).items():
            if callable(v) and not k.startswith('_') and getattr(v, '__module__', '') == mod.__name__:
                tests[k] = v
                FILE_SIGS[k] = own
    return tests, unreached


def selftest():
    base = image()
    ok = True

    def check(what, got, want):
        nonlocal ok
        good = got == want if not isinstance(want, float) else abs(got - want) < 1e-6
        ok &= good
        print(f'  {"ok " if good else "BAD"} {what}: {got!r}' + ('' if good else f', expected {want!r}'))
    c = machine(sh4.Mem(base))
    check('__l_divs(100, 7)', c.call(names['__l_divs'], 100, 7), 14)
    check('__l_divs(-100, 7)', sh4.s32(c.call(names['__l_divs'], -100, 7)), -14)
    check('__l_mods(100, 7)', c.call(names['__l_mods'], 100, 7), 2)
    check('__l_divu(0xF0000000, 3)', c.call(names['__l_divu'], 0xF0000000, 3), 0xF0000000 // 3)
    check('__l_modu(1000001, 1000)', c.call(names['__l_modu'], 1000001, 1000), 1)
    c.w32(names['rand_seed'], 12345)
    s = 12345
    for _ in range(3):
        v = c.call(names['rand16']) & 0xFFFF
        t = (s * 4 + 2) & 0xFFFFFFFF
        s = ((t * (t + 1)) & 0xFFFFFFFF) >> 2
        check('rand16()', v, s & 0xFFFF)
    c.fr[4] = sh4.f2b(2.0)
    c.call(names['njSqrt'])
    check('njSqrt(2.0)', sh4.b2f(c.fr[0]), sh4.b2f(sh4.f2b(2.0 ** 0.5)))
    c.fr[4], c.fr[5] = sh4.f2b(1.0), sh4.f2b(1.0)
    c.call(names['atan2f'])
    check('atan2f(1.0, 1.0)', sh4.b2f(c.fr[0]), 0.7853981852531433)
    c.fr[4], c.fr[5] = sh4.f2b(-1.0), sh4.f2b(-0.5)
    c.call(names['atan2f'])
    check('atan2f(-1.0, -0.5)', sh4.b2f(c.fr[0]), -2.0344438552856445)
    p = ARENA
    for i, x in enumerate((300.0, -200.0)):
        c.w32(p + 4 * i, sh4.f2b(x))
    check('screen_out(300, -200)', c.call(names['screen_out'], p), 0)
    c.w32(p, sh4.f2b(1000.0))
    check('screen_out(1000, -200)', c.call(names['screen_out'], p), 1)
    print('interpreter:', 'OK' if ok else 'FAILED')
    return ok


def main():
    if '--selftest' in sys.argv:
        sys.exit(0 if selftest() else 1)
    if '--file' in sys.argv:        # one source: its own tests only (others' may be half written)
        mc.ONLY = Path(sys.argv[sys.argv.index('--file') + 1]).name
    tests, unreached = load_tests(mc.ONLY)
    want = [a for a in sys.argv[1:] if not a.startswith('-') and not a.endswith('.c')]
    base, results, bad = image(), {}, False
    for src, msg, rs, objects in mc.routines():
        linker = mc.Linker(names, objects)
        for name, code, relocs in rs or []:
            if name in names:       # places the file's unnamed data through the routines that match
                mc.grade(name, names[name], code, relocs, linker, funcs)
        for name, code, relocs in rs or []:
            test = tests.get(name)
            if test is None or (want and name not in want):
                continue
            results[name] = check_one(name, code, relocs, linker, test, base, unreached)
            bad |= not results[name].startswith('same')
            print(f'  {name:28} {results[name]}')
    if not want and not mc.ONLY and not JUNK:
        (mc.prog.MATCH / 'tests.tsv').write_text('# routine\tthe game\'s against ours, run (tools/difftest.py)\n' +
                                              ''.join(f'{k}\t{v}\n' for k, v in sorted(results.items())))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()

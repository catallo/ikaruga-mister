"""tests for match/src/nu_texfile.c (tools/difftest.py; match/GUIDE.md says how they are written). The GD-ROM
calls (gdFs*) and njInitTextureErrStat are recorders (model._Calls) with the results the test chooses; the library's
own routines run as the game has them, on the state the test sets up (its variables, poked)."""
from main import _fakes
from model import _Calls

# the state (the game's variables, Ghidra's names: match/include/nu_texfile.h)
DAB38, DAB40, DAB44, DAB48, DAB4C, DAB50 = 0x8C0DAB38, 0x8C0DAB40, 0x8C0DAB44, 0x8C0DAB48, 0x8C0DAB4C, 0x8C0DAB50
DAB54, DAB58, DAB5C, DAB60 = 0x8C0DAB54, 0x8C0DAB58, 0x8C0DAB5C, 0x8C0DAB60
BAB8, BABC, BAC0, BAC4, BAC8 = 0x8C13BAB8, 0x8C13BABC, 0x8C13BAC0, 0x8C13BAC4, 0x8C13BAC8

# the callees (names_sdk.tsv)
GD_CLOSE, GD_SIZE, GD_SCT_SIZE, GD_OPEN = 0x8C022EE0, 0x8C022F18, 0x8C022F32, 0x8C0237D8
GD_SEEK, GD_READ, GD_REQ, GD_STAT = 0x8C022F66, 0x8C02300A, 0x8C023170, 0x8C023490
GD_NUMRD, GD_ERRSTAT, INIT_ERR = 0x8C0234A8, 0x8C0235EC, 0x8C05D148

# the loop of nuTexFreadReq ends its test of the state (8C07060E-8C070610, 'state == 3' at its bottom) by coming
# back round: the state is 1 there, since only the copy that fits sets 3, and that one returns first
UNREACHED = {'nuTexFreadReq': 'the loop never leaves with the state 3: only the copy that fits sets it, and that returns'}

SIGS = {'gdFsOpen': 'pp>i', 'gdFsGetFileSize': 'pp>i', 'gdFsGetFileSctSize': 'pp>i', 'gdFsRead': 'pip>i',
        'gdFsClose': 'p', 'gdFsSeek': 'pii>i', 'gdFsReqRd32': 'pip>i', 'gdFsGetStat': 'p>i',
        'gdFsGetErrStat': 'p>i', 'gdFsGetNumRd': 'p>i', 'njInitTextureErrStat': ''}

NEG1 = 0xFFFFFFFF          # a recorder's result of -1 (small values are written as immediates, this is not)

_SEEN = {}


def _case(name, t, n):
    """the number of this call of the test (0 for the first seed ...), found from the run's seed, so a repeated
    run (tools/mutate.py) gets the same numbers"""
    key = t.rng.getstate()[1][:4]
    seen = _SEEN.setdefault(name, [])
    if key not in seen:
        seen.append(key)
    return seen.index(key) % n


def _file(t, k, nsct=None):
    """the file's size and sectors (DAB40, DAB44) and the block size (DAB38): the sizes are consistent"""
    nsct = nsct or t.rng.randint(1, 6)
    size = nsct * 0x800 - t.rng.randrange(0x800)
    t.poke32(DAB40, size)
    t.poke32(DAB44, nsct)
    t.poke32(DAB38, 1 + k % 3)
    return size, nsct


def nuTexFopen(t):
    """the handle (0: no file), the file's size (0: empty), the first block's read (ok or failed)"""
    k = _case('nuTexFopen', t, 25)
    size = [0, 1, 0x7FF, 0x800, 0x801, t.u32(1, 0x40000)][k % 6]
    c = _Calls(t)
    c.replace(GD_OPEN, 'pp>i', ret=0 if k % 4 == 0 else 0x8C300000 + k)
    c.replace(GD_SIZE, 'pp>i', ret=0 if size == 0 else 1, put=((1, [size]),))
    c.replace(GD_SEEK, 'pii>i', ret=0)
    c.replace(GD_REQ, 'pip>i', ret=NEG1 if k % 5 == 4 else 0)
    c.replace(GD_STAT, 'p>i', ret=1)
    c.replace(GD_ERRSTAT, 'p>i', ret=0)
    t.ret = 'r0'
    return [t.bytes(b'SAMPLE.BIN\0')]


def nuTexFclose(t):
    c = _Calls(t)
    c.replace(GD_CLOSE, 'p')
    return []


def nuFReadRequestBuffer(t):
    """the sector: out of the file, or in it; in the block already (the read is not started again) or not; the
    block's size makes the last one short or not; the read started or failed"""
    k = _case('nuFReadRequestBuffer', t, 25)
    size = t.rng.randint(1, 0x3000)
    nsct = (size + 0x7FF) >> 11
    blk = 1 + k % 3
    t.poke32(DAB38, blk)
    t.poke32(DAB40, size)
    t.poke32(DAB44, nsct)
    if k % 7 == 0:
        sector = -1
    elif k % 7 == 1:
        sector = nsct
    else:
        sector = t.rng.randrange(nsct)
    start = blk * (sector // blk) if sector >= 0 else 0
    loaded = start if k % 4 == 0 and sector >= 0 else t.rng.choice((-1, 0x7777))
    t.poke32(BAC0, loaded)
    c = _Calls(t)
    c.replace(GD_SEEK, 'pii>i', ret=0)
    c.replace(GD_REQ, 'pip>i', ret=NEG1 if k % 3 == 2 else 0)
    c.replace(GD_STAT, 'p>i', ret=t.rng.randint(0, 5))
    c.replace(GD_ERRSTAT, 'p>i', ret=0)
    t.ret = 'r0'
    return [sector & 0xFFFFFFFF]


def nuFReadRequest(t):
    """a sector and a size: small or unaligned requests go through the buffer; the others are read straight, with
    the position moved (or not, when the sector is the one last asked for), and the read failing or not"""
    k = _case('nuFReadRequest', t, 25)
    size, nsct = _file(t, k, t.rng.randint(1, 40))
    size = (0x800, 0x81E, 0x81F, 0x2000, 0x4000 + 0x800 * (k % 3))[k % 5]
    t.poke32(DAB60, 0x8C200000 + 0x20 * k if k % 3 != 2 else 0x8C200000 + 0x20 * k + 4)
    sector = -1 if k % 4 == 0 else (nsct if k % 9 == 8 else (0 if k % 4 == 1 else t.rng.randrange(nsct)))
    t.poke32(DAB54, sector if k % 6 == 0 else t.rng.randrange(nsct + 1))
    c = _Calls(t)
    c.replace(GD_SEEK, 'pii>i', ret=0)
    c.replace(GD_REQ, 'pip>i', ret=NEG1 if k % 7 == 3 else 0)
    c.replace(GD_STAT, 'p>i', ret=1)
    c.replace(GD_ERRSTAT, 'p>i', ret=0)
    t.ret = 'r0'
    return [sector & 0xFFFFFFFF, size]


# (state, gdFsGetStat, flag (DAB4C), bytes left (DAB5C), gdFsGetNumRd): one case each
COMBOS = [(2, 1, 1, 10, 3), (2, 1, 1, 5, 9), (2, 1, 1, 4, 4), (2, 1, 0, 0, 0), (2, 0, 0, 0, 0), (2, 2, 1, 0, 0),
          (2, 3, 0, 0, 0), (2, 4, 1, 0, 0), (2, 5, 0, 0, 0), (0, 1, 0, 0, 0), (0, 0, 0, 0, 0), (0, 5, 0, 0, 0),
          (0, 2, 0, 0, 0), (1, 1, 1, 4, 2), (3, 1, 1, 4, 2), (4, 1, 0, 0, 0), (5, 1, 0, 0, 0), (2, 1, 1, 3, 1),
          (2, 1, 0, 6, 2), (0, 3, 0, 0, 0), (0, 4, 0, 0, 0), (2, 1, 1, 8, 8), (2, 1, 1, 2, 2), (1, 0, 0, 0, 0),
          (2, 5, 1, 0, 0), (2, 6, 0, 0, 0), (0, 6, 0, 0, 0)]


def nuFReadStatus(t):
    """the state the read is in, and what the GD-ROM says of it, one case each (COMBOS)"""
    k = _case('nuFReadStatus', t, len(COMBOS))
    state, stat, flag, left, nrd = COMBOS[k]
    t.poke32(DAB50, state)
    t.poke32(DAB4C, flag)
    t.poke32(DAB5C, left)
    t.poke32(DAB58, t.rng.randint(0, 0x4000))
    t.poke32(DAB60, 0x8C200000 + 0x100 * k)
    t.poke32(DAB48, t.rng.randint(0, 0x7FF))
    c = _Calls(t)
    c.replace(GD_STAT, 'p>i', ret=stat)
    c.replace(GD_NUMRD, 'p>i', ret=nrd)
    return []


nuFReadStatus.calls = len(COMBOS)


def nuFReadCheckBuffer(t):
    """the buffer holds the sectors from its first on, for its count: a sector before, in or after them, or no
    block at all (the first sector is -1)"""
    k = _case('nuFReadCheckBuffer', t, 25)
    first = (-1, 0, 4, 8, 3)[k % 5]
    n = t.rng.randint(1, 4)
    t.poke32(BAC0, first & 0xFFFFFFFF)
    t.poke32(BAC4, n)
    sector = max(0, (first if first >= 0 else 0) + t.rng.randint(-2, n + 1))
    t.ret = 'r0'
    return [sector]


def nuTexFreadReq(t):
    """takes bytes of the file from the position, in the state the case gives: nothing to do (0, 2 or the state
    itself), the first call of a read (3), a read going on (1), a failed one (4); the block in the buffer or not;
    the position past the end, or within the file, aligned to a sector or not; the GD-ROM's answers"""
    k = _case('nuTexFreadReq', t, 25)
    size = 0 if k == 0 else (0x800 if k % 4 == 0 else t.rng.randint(1, 0x3000))   # aligned: one sector ends it
    fsize, nsct = _file(t, k)
    blk = 1 + k % 3
    state = (3, 1, 2, 0, 4, 3, 1, 5, 3, 1)[k % 10]
    t.poke32(DAB50, state)
    t.poke32(DAB4C, t.rng.choice((0, 1)))
    t.poke32(DAB5C, size)                                   # the bytes left: the size asked for
    if k % 9 == 8:
        pos = (nsct + 1) * 0x800 + t.rng.randrange(0x800)       # past the end: the error
        t.poke32(DAB50, 3)
    elif k % 4 == 0:
        pos = t.rng.randrange(max(1, nsct - 1)) * 0x800         # on a sector, not the last
    else:
        pos = fsize - t.rng.randint(1, 0x180) if k % 4 == 1 else t.rng.randrange(fsize)
    t.poke32(DAB58, pos)
    sect = pos >> 11
    st = (sect // blk) * blk
    if k % 4 == 3:
        t.poke32(BAC0, t.rng.choice((-1, 0x7777)) & 0xFFFFFFFF)  # not in the buffer: a read is asked for
    else:
        t.poke32(BAC0, st)
        t.poke32(BAC4, min(blk, nsct - st))
        t.poke32(BAC8, min(min(blk, nsct - st) * 0x800, fsize - st * 0x800))
    t.poke32(BABC, t.buf(0x3000))
    t.poke32(DAB60, t.buf(0x3000))
    c = _Calls(t)
    # the GD-ROM's status, by case: what nuFReadStatus does with the state (state 2 and 0: 0 keeps it, 1 moves it
    # on, 5 fails it)
    stat = 1 if k in (12, 13) else (1, 0, 0, 0, 1, 1, 1, 1, 1, 0)[k % 10]
    if k in (22, 23):
        stat = 5
    c.replace(GD_STAT, 'p>i', ret=stat)
    c.replace(GD_NUMRD, 'p>i', ret=t.rng.randint(0, 2000))
    c.replace(GD_SEEK, 'pii>i', ret=0)
    c.replace(GD_REQ, 'pip>i', ret=NEG1 if k % 6 == 5 else 0)
    c.replace(GD_ERRSTAT, 'p>i', ret=0)
    t.ret = 'r0'
    return [t.buf(0x3000), size]


def nuTexFread(t):
    """nuTexFreadReq stands in for the reads, giving back in turn: 0 (waiting: the loop asks again), then 1 (all
    taken), 2, or -1 (an error); or 1 straight away, or -1"""
    k = _case('nuTexFread', t, 5)
    answers = ([0, 1], [0, 2], [0, NEG1], [1], [NEG1])[k]
    _fakes(t, {'nuTexFreadReq': 2}, list(answers) + [1] * 4)
    t.ret = 'r0'
    return [t.buf(16), t.rng.randint(1, 0x100)]


def nuTexFseek(t):
    """the position: from the start, from where it is, from the end, or another type (nothing)"""
    k = _case('nuTexFseek', t, 4)
    t.poke32(DAB40, t.rng.randint(0, 0x40000))
    t.poke32(DAB58, t.rng.randint(0, 0x40000))
    return [t.rng.randint(0, 0x10000), k]


def nuTexFreadAll(t):
    """the file opened or not; the buffer too small for its sectors or not; the read ok or failed"""
    k = _case('nuTexFreadAll', t, 25)
    nsct = t.rng.randint(1, 4)
    size = nsct * 0x800 - 1 if k % 3 == 0 else nsct * 0x800 + t.rng.randrange(0x1000)
    c = _Calls(t)
    c.replace(INIT_ERR, '', ret=0)
    c.replace(GD_OPEN, 'pp>i', ret=0 if k % 4 == 0 else 0x8C300000 + k)
    c.replace(GD_SCT_SIZE, 'p-', ret=1, put=((1, [nsct]),))     # its second argument: the frame's local
    c.replace(GD_READ, 'pip>i', ret=NEG1 if k % 5 == 4 else 0)
    c.replace(GD_CLOSE, 'p')
    t.ret = 'r0'
    return [t.bytes(b'SAMPLE.BIN\0'), t.buf(0x3000), size]

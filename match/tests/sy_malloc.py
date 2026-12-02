"""tests for match/src/sy_malloc.c (tools/difftest.py; match/GUIDE.md says how they are written).

Each call builds the heap as a run of allocations and frees leaves it: blocks of 1 to 12 units in address order, each
free or in use, free neighbours merged (free() never leaves two side by side). The free blocks are linked from the head
(8C11B170) in address order, and the rover (8C11B190) is at the head or at one of them. Every word of every block is
junk (the same in both runs), so a word a routine leaves out, or copies to the wrong place, shows. The default
interface (sygMallocIF, 8C0D72CC) is in use. Every routine here runs as the game's code in both runs, what it calls too.

Not tested: syMalloc (8C02D6C6) and syFree (8C02D794). tools/difftest.py replaces those two addresses with its own
allocator (hooks), so the game's own code never runs at them in a test; they are left out of match/src for now.
"""

HEAD = 0x8C11B170          # the free list's head: a block of size 0
IF = 0x8C11B16C            # the interface in use (SYS_MALLOC_IF *)
ROVER = 0x8C11B190
HSTART = 0x8C11B194
HBYTES = 0x8C11B198
HBASE = 0x8C11B19C
DEFAULT_IF = 0x8C0D72CC    # sygMallocIF: malloc, free, calloc, realloc
HEAP = 0x8C200000          # the test's heap: clear of the image, the bss, the arena and the stack

SIGS = {}


def _build(t, n=None):
    """the heap as allocations and frees leave it. Returns (alloc, free): alloc is a list of (data address, units) of
    the blocks in use, free of (block address, units) of the free ones, in address order"""
    n = t.rng.randint(4, 96) if n is None else n
    blocks, i = [], 0
    while i < n:
        length = min(t.rng.choice((1, 1, 2, 2, 3, 4, 5, 8, 12)), n - i)
        free = t.rng.random() < 0.5
        if free and blocks and blocks[-1][2]:
            s, l, _ = blocks[-1]
            blocks[-1] = (s, l + length, True)          # free neighbours are one block
        else:
            blocks.append((i, length, free))
        i += length
    alloc, free = [], []
    for s, l, f in blocks:
        a = HEAP + 32 * s
        for w in range(8 * l):                          # junk everywhere: headers and data
            t.poke32(a + 4 * w, t.rng.getrandbits(32))
        t.poke32(a + 4, l)
        if f:
            free.append((a, l))
        else:
            alloc.append((a + 32, l))
    for k, (a, _) in enumerate(free):
        t.poke32(a, free[k + 1][0] if k + 1 < len(free) else HEAD)
    t.poke32(HEAD, free[0][0] if free else HEAD)
    t.poke32(HEAD + 4, 0)
    t.poke32(ROVER, t.rng.choice([HEAD] + [a for a, _ in free]))
    t.poke32(HSTART, HEAP)
    t.poke32(HBYTES, 32 * n)
    t.poke32(HBASE, HEAP)
    t.poke32(IF, DEFAULT_IF)
    return alloc, free


def _bytes(t, units):
    """a request that gives a block of that many units (the header's included): up to 31 bytes less than a whole
    number of units, so the request rounds to exactly that"""
    return max(0, (units - 1) * 32 - t.rng.randint(0, 31))


def _size(t, free):
    """a request: an exact fit or a cut from a free block (most often), or one that may not be had"""
    sizes = [l for _, l in free]
    k = t.rng.random()
    if sizes and k < 0.4:
        return _bytes(t, t.rng.choice(sizes))
    if sizes and k < 0.7:
        return _bytes(t, max(1, t.rng.choice(sizes) - t.rng.randint(1, 3)))
    return _bytes(t, t.rng.randint(1, 120))


def syMalloc_default_malloc(t):
    _, free = _build(t)
    t.ret = 'r0'
    return [_size(t, free)]


def syMalloc_default_free(t):
    alloc, _ = _build(t)
    # the block of a data address is 32 bytes below it: the routine is given the data address
    return [alloc[t.rng.randrange(len(alloc))][0] if alloc and t.rng.random() < 0.88 else 0]


def syMalloc_default_realloc(t):
    alloc, free = _build(t)
    if not alloc:
        alloc, free = _build(t, 8)
    p, units = alloc[t.rng.randrange(len(alloc))]
    k = t.rng.random()
    if k < 0.3:
        want = units                                  # the same size
    elif k < 0.55:
        want = max(1, units + t.rng.randint(-3, 4))   # a little bigger or smaller
    elif k < 0.85:
        want = t.rng.randint(1, 14)
    else:
        want = t.rng.randint(15, 150)                 # rarely possible
    t.ret = 'r0'
    return [p, _bytes(t, want)]


def syMalloc_default_calloc(t):
    _build(t)
    t.ret = 'r0'
    return [t.rng.choice((0, 1, 1, 2, 3, 5, 7)),
            t.rng.choice((0, 1, 2, 3, 4, 5, 31, 32, 33, 64, 100, 256, 0x800, 0x1800))]


def syMallocInit(t):
    t.poke32(IF, t.rng.choice((0, DEFAULT_IF)))
    start = t.rng.choice((HEAP, HEAP + 0x10, HEAP + 0x1F, HEAP + 0x20, HEAP + 0x3F, HEAP + 0x1000))
    size = t.rng.choice((0, 1, 31, 32, 63, 64, 96, 127, 512, 0x1000 + t.rng.randint(0, 0x1000)))
    return [start, size]


def syMallocChangeIF(t):
    t.poke32(IF, t.rng.choice((DEFAULT_IF, 0x8C100000 + 4 * t.rng.randint(0, 0x1000))))
    t.ret = 'r0'
    return [t.rng.choice((0, 0, DEFAULT_IF, 0x8C100000 + 4 * t.rng.randint(0, 0x1000)))]


def malloc(t):
    _, free = _build(t)
    t.ret = 'r0'
    return [_size(t, free)]


def free(t):
    alloc, _ = _build(t)
    return [alloc[t.rng.randrange(len(alloc))][0] if alloc and t.rng.random() < 0.85 else 0]


def realloc(t):
    alloc, _ = _build(t)
    if not alloc:
        alloc, _ = _build(t, 8)
    p, units = alloc[t.rng.randrange(len(alloc))]
    t.ret = 'r0'
    return [p, _bytes(t, t.rng.choice((units, max(1, units + t.rng.randint(-3, 4)), t.rng.randint(1, 14))))]


def calloc(t):
    _build(t)
    t.ret = 'r0'
    return [t.rng.choice((1, 2, 3)), t.rng.choice((0, 1, 4, 5, 32, 100, 0x800))]


def syRealloc(t):
    alloc, _ = _build(t)
    if not alloc:
        alloc, _ = _build(t, 8)
    p, units = alloc[t.rng.randrange(len(alloc))]
    t.ret = 'r0'
    return [p, _bytes(t, t.rng.choice((units, max(1, units + t.rng.randint(-3, 4)), t.rng.randint(1, 14))))]


def syCalloc(t):
    _build(t)
    t.ret = 'r0'
    return [t.rng.choice((1, 2, 6)), t.rng.choice((0, 3, 33, 100))]

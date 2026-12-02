"""tests for match/src/nu_binary.c (tools/difftest.py; match/GUIDE.md says how they are written). Sega's file calls
(gdFs*) are recorders (model._Calls) with the results the test chooses; the rest runs as the game has it."""
import struct

from model import _Calls

HEAP = 0x8CA00000                # difftest's heap: the first syMalloc of a run returns this
GD_OPEN, GD_SCT_SIZE, GD_READ, GD_CLOSE = 0x8C0237D8, 0x8C022F32, 0x8C02300A, 0x8C022EE0
TAGS = [b'NJIN', b'NJCM', b'NJBM', b'NJTL', b'NJLI', b'NJCA', b'NMDM', b'NLIM', b'NCAM', b'NSSM']

SIGS = {'gdFsOpen': 'pp>p', 'gdFsGetFileSctSize': 'p-', 'gdFsRead': 'pip>i', 'gdFsClose': 'p'}

_SEEN = {}

# the game's type test ends in a jump (8C070092) after the 0x00, 0x40, 0x80 and 0xC0 tests: the byte's top two
# bits are one of those four, so it cannot run
UNREACHED = {'nuReadBinary': 'a POF0 byte has one of the four values of its top two bits, and all four are tested'}


def _case(name, t, n):
    """the number of this call of the test (0 for the first seed ...), found from the run's seed, so a repeated
    run (tools/mutate.py) gets the same numbers"""
    key = t.rng.getstate()[1][:4]
    seen = _SEEN.setdefault(name, [])
    if key not in seen:
        seen.append(key)
    return seen.index(key) % n


def _encode(delta, form):
    """one POF0 entry: the words since the last one (delta), in one, two or four bytes (form 1, 2, 3)"""
    if form == 1:
        return bytes([0x40 | delta])
    if form == 2:
        return bytes([0x80 | delta >> 8, delta & 0xFF])
    return bytes([0xC0 | delta >> 24, delta >> 16 & 0xFF, delta >> 8 & 0xFF, delta & 0xFF])


def _pof(offsets, forms, pads):
    """a POF0 table for byte offsets (multiples of 4, ascending) into a block; the forms cycle over the entries,
    and a pad byte goes before every other entry if pads"""
    out, prev = b'', 0
    for i, off in enumerate(offsets):
        if pads and i % 2 == 1:
            out += b'\x00'
        out += _encode((off - prev) // 4, forms[i % len(forms)])
        prev = off
    return out


def _record(tag, data, table=None, after=b'NOPE'):
    """a part as the file has it: tag, size (little-endian), data, then a POF0 table (or what follows instead)"""
    rec = tag + struct.pack('<I', len(data)) + data
    if table is None:
        return rec + after
    return rec + b'POF0' + struct.pack('<I', len(table)) + table


def nuSwapCNK(t):
    t.ret = 'r0'
    return [t.rng.choice((0, 0x4E4A494E, 0xFFFFFFFF, t.u32(0, 0xFFFFFFFF)))]


def nuCloseBinary(t):
    return [t.rng.choice((t.buf(16), t.u32(0x8C000000, 0x8CFFFFFF)))]


def nuOpenBinary(t):
    """the file: not found (handle 0) on some calls; a size of one sector or not (the call's result, and the size
    it writes); the read's result. The last five calls find no memory for their first syMalloc (the 20th to
    24th: with a file of one sector, so they all reach it)."""
    k = _case('nuOpenBinary', t, 25)
    hn_zero = k < 20 and k % 4 == 0
    sct_ok = k >= 20 or k % 3 != 2
    c = _Calls(t)
    c.replace(GD_OPEN, 'pp>p', ret=0 if hn_zero else 0x8C300000 + 0x40 * k)
    c.replace(GD_SCT_SIZE, 'p-', ret=1 if sct_ok else 0, put=((1, [t.rng.randint(1, 3)]),))   # its 2nd: a local
    c.replace(GD_READ, 'pip>i', ret=0xFFFFFFFF if k % 5 == 4 else 0)
    c.replace(GD_CLOSE, 'p')
    t.ret = 'r0'
    return [t.bytes(b'SAMPLE.BIN\0')]


def nuReadBinary(t):
    """a part of a file in memory, from *fpos: its tag (one of the ten the game knows, or not), its size and data,
    then a POF0 table, or not. Case by case: each known tag, a tag not known, no table, a table with each kind of
    entry (one, two or four bytes, pads), zero words and nonzero ones, an empty table, an empty part, a part after
    some other bytes, and the last five with the first syMalloc failing."""
    k = _case('nuReadBinary', t, 25)
    lead = bytes(t.rng.randrange(256) for _ in range(13 if k == 19 else 0))
    tag = TAGS[k % 10] if 1 <= k <= 10 or k >= 20 else (b'ZZZZ' if k == 0 else TAGS[0])
    nw = 1 if k == 17 else t.rng.randint(4, 12)
    zeros = set(range(nw)) if k == 18 else set(i for i in range(nw) if t.rng.random() < 0.3)
    data = b''.join(struct.pack('<I', 0 if i in zeros else t.rng.randint(1, 0xFFFF)) for i in range(nw))
    cand = [i for i in range(nw) if i not in zeros] + [i for i in range(nw) if i in zeros]
    reloc = sorted(t.rng.sample(cand, min(len(cand), t.rng.randint(1, 6)))) if nw and k != 12 else []
    offsets = [4 * i for i in reloc]
    if k == 11:
        blob = _record(tag, data, None, b'NOPE')
    elif k == 16:
        blob = _record(tag, data, None, b'')
    elif k == 12:
        blob = _record(tag, data, b'')
    elif k == 17:
        blob = _record(tag, data, b'\x00\x00\x00')
    elif k == 13:
        blob = _record(tag, data, _pof(offsets, [1], True))
    elif k == 14:
        blob = _record(tag, data, _pof(offsets, [2], False))
    elif k == 15:
        # one entry 0x10003 words on (262156 bytes): the word there is poked nonzero, so a fix-up of the wrong
        # word (the entry read with its second byte shifted) shows
        t.poke32(HEAP + 0x4000C, 0x1234)
        blob = _record(tag, data, _encode(0x10003, 3))
    elif k == 18:
        # an entry with the top bits set: 64 MB on, outside the machine's RAM (the same bad address in both runs)
        blob = _record(tag, data, _encode((1 << 24) | 5, 3))
    elif k == 0:
        blob = _record(b'ZZZZ', data, None, b'POF0' + struct.pack('<I', 0))
    else:
        blob = _record(tag, data, _pof(offsets, [1, 2, 3], k % 2 == 0))
    base = t.bytes(lead + blob)
    fpos = t.words([len(lead)])
    ptype = t.words([0x5A5A5A5A])
    return [base, fpos, ptype]

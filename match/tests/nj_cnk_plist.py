"""tests for match/src/nj_cnk_plist.c (tools/difftest.py; match/GUIDE.md says how they are written).

njCnkEasyPlist runs deep: the blend, texture, material, start and strip routines are the programs' (store-queue blocks in
the arena buffers of the buffer record). The lists have 1 to 4 chunks of the kinds blend, tiny (a plain texture, and
a bump one with its six more words), material (types 0x10 to 0x17), strips (0x40, 0x41, 0x42, flag bytes random), a
cache chunk (the list ends there) and a use-the-cache chunk (a kept list is run); near is 0 or not; the vertex type is 0x23 or
another; nj_cnk_total is above or not above near; nj_flags has bit 11 set and clear. The screen-vertex buffer has 8
entries. njCnkEasyDrawModel is shallow: the clip test, the vertex list and the polygon list are noted."""
import struct

NJ_PARAM, NJ_BUF, NJ_END, NJ_FLAGS = 0x8C11ECC8, 0x8C11ECCC, 0x8C11EF38, 0x8C11EB6C
TOTAL, DEPTH, CACHE, OVERRIDE, ATTR_AND, ATTR_OR = 0x8C130C44, 0x8C130C48, 0x8C130C4C, 0x8C11EBA0, 0x8C11EB88, 0x8C11EB8C
DRAW, CALC = 0x8C11EB84, 0x8C11EB80
COUNTS = {}

SIGS = {'njCnkModelClip': 'p>i', 'njCnkEasyVlist': 'pp>i', 'njCnkEasyPlist': 'piip'}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _strip_body(r, textured, skip):
    ns = r.randrange(1, 3)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 6)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            out.append(r.randrange(-1, 6))
            if textured:
                out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    return ns | skip << 14, out


def _chunks(t, k, vbuf_ok=True):
    """the shorts of a polygon list"""
    r = t.rng
    chunks = []
    chunks_kinds = []
    for j in range(r.randrange(2, 5)):
        out = []
        pick = k % 12 if j == 0 else r.randrange(12)
        if j > 0 and chunks_kinds[-1] in ('tinybump', 'tiny'):
            pick = (4, 8, 5)[(k + j) % 3]            # the strips a bump texture is for
        kind = ('blend', 'tiny', 'material', 'strip0', 'strip1', 'strip2', 'null', 'tinybump', 'strip1', 'strip0', 'tiny4', 'strip3')[
            pick]
        flags = r.choice((0, 0x2A, 0x08, 0x20, 0x02, 0x28, 0x0A, r.getrandbits(8)))
        if kind == 'blend':
            out += [(flags << 8 | 1) - (0x10000 if flags & 0x80 else 0)]
        elif kind == 'null':
            out += [(0, 2, 3, 6, 7, 3, 3)[(k + 2 * j) % 7]]
        elif kind in ('tiny', 'tinybump'):
            tex = r.randrange(2) if kind == 'tinybump' else r.randrange(2, 4)      # textures 0, 1 are of type 4: bump
            out += [(flags << 8 | 8 | r.randrange(8)) - (0x10000 if flags & 0x80 else 0), tex | r.getrandbits(3) << 13]
            if kind == 'tinybump':
                out += [0x18 | r.getrandbits(8) << 8] + [r.randrange(-32768, 32768) for _ in range(7)]
        elif kind == 'tiny4':             # a bump-type texture whose next word has no bump bits: a strip chunk follows
            fl, body = _strip_body(r, False, 0)
            out += [flags << 8 | 8, r.randrange(2), 0x40, len(body) + 1, fl] + body
        elif kind == 'material':
            ty = 0x10 + r.randrange(8)
            body = [r.randrange(-32768, 32768) for _ in range(r.choice((0, 2, 4, 6)))]
            out += [flags << 8 | ty, len(body)] + body
        else:
            ty = {'strip0': 0x40, 'strip1': 0x41, 'strip2': 0x42, 'strip3': 0x43}[kind]
            fl, body = _strip_body(r, ty != 0x40, r.randrange(4))
            out += [(flags << 8 | ty) - (0x10000 if flags & 0x80 else 0), len(body) + 1, fl] + body
        chunks.append(out)
        chunks_kinds.append(kind)
    return chunks


def _pack(v):
    return struct.pack('<%dh' % len(v), *[(x + 0x8000) % 0x10000 - 0x8000 for x in v])


def _build(t, k):
    r = t.rng
    chunks = _chunks(t, k)
    out = [x for c in chunks for x in c]
    mode = k % 5
    if mode == 3:                         # a cache chunk: the list ends there
        idx = r.randrange(4)
        head = [x for c in chunks[: r.randrange(0, len(chunks) + 1)] for x in c]
        out = head + [idx << 8 | 4] + [x for c in _chunks(t, k + 1) for x in c]
    elif mode == 4:                       # a use-the-cache chunk: a kept list
        idx = r.randrange(4)
        kept = [x for c in _chunks(t, k + 2) for x in c] + [0xFF]
        t.poke32(CACHE + 4 * idx, t.bytes(_pack(kept)))
        head = [x for c in chunks[: r.randrange(0, len(chunks) + 1)] for x in c]
        out = head + [idx << 8 | 5] + out
    out += [0xFF, 0, 0, 0, 0, 0, 0, 0, 0, 0]
    return _pack(out)


def _setup(t, k):
    r = t.rng
    t.poke32(NJ_PARAM, 0)
    words = [r.getrandbits(32) for _ in range(16)]
    descs = []
    for i in range(4):
        q = t.words([r.getrandbits(32), (0x00040000 if i < 2 else 0x00030000) | r.getrandbits(16)])
        descs.append(t.words([r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), q]))
    entries = t.words([w for d in descs for w in (r.getrandbits(32), r.getrandbits(32), d)])
    words[10] = t.words([entries])
    t.poke32(NJ_PARAM, t.words(words))
    t.poke32(NJ_BUF, t.words([_align(t, 32 * 40), 0, _align(t, 32 * 40), 0]))
    t.poke32(NJ_END, 0)
    t.poke32(NJ_FLAGS, r.choice((0, 0x800, 0x400, 0x1000, 0x1400, 0x8000, r.getrandbits(32))))
    t.poke32(OVERRIDE, r.getrandbits(32))
    t.poke32(ATTR_AND, r.getrandbits(32))
    t.poke32(ATTR_OR, r.getrandbits(32) & 0x2A00)
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(DEPTH, r.randrange(4))
    for i in range(4):
        t.poke32(CACHE + 4 * i, 0)
    for i in range(4):
        t.pokef(0x8C0D8380 + 4 * i, r.uniform(0, 1))
        t.pokef(0x8C0D8390 + 4 * i, r.uniform(0, 1))
    for i in range(4):
        t.pokef(0x8C0DA8A0 + 4 * i, r.uniform(0.1, 1))
    pad = t.words([0] * 16)
    entries = []
    for _ in range(8):
        entries += [struct.unpack('<I', struct.pack('<f', r.uniform(-500, 500)))[0] for _ in range(3)]
        entries.append(r.choice((struct.unpack('<I', struct.pack('<f', r.uniform(0, 1)))[0], r.getrandbits(32))))
    return t.words(entries)


def njCnkEasyPlist(t):
    k = _k('njCnkEasyPlist', 160)
    r = t.rng
    vbuf = _setup(t, k)
    near = 0 if k in (7, 13, 19) else (0, 0, 1, 2, 3)[k % 5] if k < 20 else r.choice((0, 1, 5))
    t.poke32(TOTAL, near + r.choice((-1, 0, 1, 4)) if k % 3 else near + 3)
    raw = _build(t, k)
    plist = t.bytes(raw)
    return [plist, 0x23 if k % 2 == 0 else r.choice((0x29, 0x2A, 0)), near, vbuf]


def njCnkEasyDrawModel(t):
    k = _k('njCnkEasyDrawModel')
    t.shallow = True
    t.ret = 'r0'
    r = t.rng
    t.poke32(NJ_FLAGS, r.choice((0, 0x100, 0x100, r.getrandbits(32))))
    t.poke32(0x8C11EB78, t.buf(0x400))
    t.poke32(0x8C130C40, r.getrandbits(4))
    model = t.buf(0x20)
    vl = 0 if k % 6 == 5 else t.buf(16)
    pl = 0 if k % 4 == 3 else t.buf(16)
    t.poke32(model, vl)
    t.poke32(model + 4, pl)
    t.pokef(model + 0x14, r.choice((-1.0, 0.0, 2.0, r.uniform(0.1, 9))))
    return [model]


njCnkEasyPlist.calls = 160      # the lists are random: enough of them for every chunk kind and every branch

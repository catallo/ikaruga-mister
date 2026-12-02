"""tests for match/src/nj_cnk_simple_list.c (tools/difftest.py; match/GUIDE.md says how they are written).

njCnkSimpleVlist: the vertex routines of the table (njCnkSimpleVertexV ... VND8) and njCnkSimpleVertexVNNF write to the store
queue (not RAM to the interpreter), so they are noted with their arguments (the single light, and the head for VNNF) and
return a count that varies with the run; njSqAddress is run deep on addresses in each region of its table. The lists have 1
to 4 chunks of the types the routine knows (0x22 to 0x2C, the entries with no routine, the types outside the table), heads
with and without 0x8000, the 0x0200 flag on a VNNF chunk, indexes of both signs, counts of both signs. The list's record
(at the light's vertex list), the totals, _nj_calc_vertex_, the flag word and the store-queue addresses are compared."""
import struct

PLIST_NJ_PARAM, PLIST_NJ_BUF, PLIST_NJ_END, PLIST_NJ_FLAGS = 0x8C11ECC8, 0x8C11ECCC, 0x8C11EF38, 0x8C11EB6C
PLIST_TOTAL, PLIST_DEPTH, PLIST_CACHE = 0x8C130C44, 0x8C130C48, 0x8C130C4C
PLIST_ATTR_AND, PLIST_ATTR_OR = 0x8C11EB88, 0x8C11EB8C
PLIST_INTENS, PLIST_BUMP, PLIST_BUMP_F = 0x8C11EA98, 0x8C11EA9C, 0x8C11F020
PLIST_LIGHT_AMBIENT = 0x8C11EFE0 + 16
PLIST_LCOLOR, PLIST_DIFFUSE, PLIST_SPECULAR = 0x8C0DA8C0, 0x8C0D83A0, 0x8C0D83C0
PLIST_NEAR = 0x8C130C40
SIGS = {
    'njCnkSimpleVertexV': 'p>i', 'njCnkSimpleVertexV1': 'p>i', 'njCnkSimpleVertexVD8': 'p>i', 'njCnkSimpleVertexVN': 'p>i',
    'njCnkSimpleVertexVN1': 'p>i', 'njCnkSimpleVertexVND8': 'p>i', 'njCnkSimpleVertexVNNF': 'pi>i',
    'FUN_8c02dce4': 'i>i', 'njSqAddress': 'i>i',
}
CALC_VERTEX, NEAR, TOTAL, INTENS = 0x8C11EB7C, 0x8C130C40, 0x8C130C44, 0x8C11EA98
LIGHT, VLIST = 0x8C11EFE0, 0x8C11EFF4
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def njSqAddress(t):
    k = _k('njSqAddress')
    t.ret = 'r0'
    r = t.rng
    his = [0x0000, 0x0BFF, 0x0C00, 0x0CFF, 0x0D00, 0x0DFF, 0x0E00, 0x0FFF, 0x1000, 0x108F, 0x1090, 0x1FFF, 0x2000,
           0x9C00, 0x8CD0, 0x4C00]
    hi = his[k % len(his)] if k < 16 else r.choice((r.randrange(0, 0x2000), r.randrange(0xB00, 0x1100)))
    return [(r.getrandbits(3) << 29 | hi << 16 | r.getrandbits(16)) & 0xFFFFFFFF]


def _chunk(r, head, nwords, count, index):
    """a chunk: head, size, index, count, then nwords - 1 words of data (size counts the index and count word)"""
    data = [r.getrandbits(32) for _ in range(nwords)]
    return struct.pack('<hhhh', head, nwords + 1, index, count) + b''.join(struct.pack('<I', w) for w in data)


def njCnkSimpleVlist(t):
    k = _k('njCnkSimpleVlist')
    t.shallow = True
    r = t.rng
    t.poke32(CALC_VERTEX, r.getrandbits(32))
    t.poke32(NEAR, r.getrandbits(8))
    t.poke32(TOTAL, r.getrandbits(8))
    t.poke32(INTENS, r.getrandbits(8))
    types = [0x29, 0x2A, 0x2C, 0x2B, 0x22, 0x24, 0x23, 0x30, 0x25, 0x2D, 0x20, 0x21, 0x26, 0x1F, 0x2C]
    out = b''
    nchunks = r.randrange(1, 5)
    for j in range(nchunks):
        ty = types[(k + j * 3) % len(types)] if k < 20 else r.choice(types)
        flags = r.choice((0, 0x80, 0x02, 0x82, r.getrandbits(8)))
        head = (flags << 8 | ty)
        if head & 0x8000:
            head -= 0x10000
        count = r.choice((1, 2, 3, 5, -2, 0x7FFF - 0x7F00))
        index = r.choice((0, 1, 2, 5, -3, -1))
        out += _chunk(r, head, r.randrange(1, 12), count, index)
    out += struct.pack('<hh', 0xFF, r.getrandbits(15))
    return [t.bytes(out), t.buf(0x400)]


def _pk(name, n=25):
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


FLAGS = (0x01, 0x02, 0x03, 0x04, 0x08, 0x0A, 0x0B, 0x0C, 0x0E, 0x0F, 0x20, 0x21, 0x2A, 0x28, 0x40, 0x41, 0x42, 0x44,
         0x48, 0x4A, 0x60, 0x80, 0x81, 0x8A, 0xC0, 0xC8, 0x00, 0x05, 0x09, 0x06, 0x48, 0x40, 0x48, 0x4A)  # the head flag bytes


def _chunks(t, k):
    """the chunks of a polygon list, as shorts: blend, tiny (a plain texture, a bump one with its six words, a
    bump-type texture with no bump bits followed by a strip), material, the strips of the three kinds and one type
    past them (67: nothing), null types"""
    r = t.rng
    chunks = []
    kinds = []
    for j in range(r.randrange(2, 5)):
        out = []
        pick = k % 12 if j == 0 else r.randrange(12)
        if j > 0 and kinds[-1] in ('tinybump', 'tiny'):
            pick = (4, 8, 5)[(k + j) % 3]            # the strips a bump texture is for
        kind = ('blend', 'tiny', 'material', 'strip0', 'strip1', 'strip2', 'null', 'tinybump', 'strip1', 'strip2', 'tiny4',
                'strip3')[pick]
        flags = FLAGS[(k + j) % len(FLAGS)] if r.random() < 0.7 else r.choice(FLAGS)
        if kind == 'blend':
            out += [(flags << 8 | 1) - (0x10000 if flags & 0x80 else 0)]
        elif kind == 'null':
            out += [(0, 2, 3, 6, 7)[r.randrange(5)]]
        elif kind in ('tiny', 'tinybump'):
            tex = r.randrange(2) if kind == 'tinybump' else r.randrange(2, 4)      # textures 0, 1 are of type 4: bump
            out += [(flags << 8 | 8 | r.randrange(8)) - (0x10000 if flags & 0x80 else 0), tex | r.getrandbits(3) << 13]
            if kind == 'tinybump':
                out += [0x18 | r.getrandbits(8) << 8] + [r.randrange(-32768, 32768) for _ in range(7)]
        elif kind == 'tiny4':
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
        kinds.append(kind)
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
        t.poke32(PLIST_CACHE + 4 * idx, t.bytes(_pack(kept)))
        head = [x for c in chunks[: r.randrange(0, len(chunks) + 1)] for x in c]
        out = head + [idx << 8 | 5] + out
    out += [0xFF, 0, 0, 0, 0, 0, 0, 0, 0, 0]
    return _pack(out)


def _setup(t, k):
    r = t.rng
    t.poke32(PLIST_NJ_PARAM, 0)
    words = [r.getrandbits(32) for _ in range(16)]
    descs = []
    for i in range(4):
        q = t.words([r.getrandbits(32), (0x00040000 if i < 2 else 0x00030000) | r.getrandbits(16)])
        descs.append(t.words([r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), q]))
    entries = t.words([w for d in descs for w in (r.getrandbits(32), r.getrandbits(32), d)])
    words[10] = t.words([entries])
    t.poke32(PLIST_NJ_PARAM, t.words(words))
    t.poke32(PLIST_NJ_BUF, t.words([_align(t, 32 * 40), 0, _align(t, 32 * 40), 0]))
    t.poke32(PLIST_NJ_END, 0)
    t.poke32(PLIST_NJ_FLAGS, (0x200 if (k >> 2) & 1 else 0) | (0x800 if (k >> 3) & 1 else 0) | r.choice((0, 0x400, 0x1000, 0x8000)))
    t.poke32(PLIST_ATTR_AND, r.getrandbits(32))
    t.poke32(PLIST_ATTR_OR, r.getrandbits(32) & 0x2A00)
    t.poke32(PLIST_DEPTH, r.randrange(4))
    t.poke32(PLIST_INTENS, k & 1)
    t.poke32(PLIST_BUMP, (k >> 1) & 1)
    for i in range(4):
        t.poke32(PLIST_CACHE + 4 * i, 0)
    for i in range(4):
        t.pokef(PLIST_DIFFUSE + 4 * i, r.uniform(0, 1))
        t.pokef(PLIST_SPECULAR + 4 * i, r.uniform(0, 1))
        t.pokef(PLIST_LCOLOR + 4 * i, r.uniform(0.1, 1))
    t.pokef(PLIST_LIGHT_AMBIENT, r.choice((0.0, 0.5, r.uniform(0, 1))))
    entries = []
    for _ in range(8):
        entries += [struct.unpack('<I', struct.pack('<f', r.uniform(-500, 500)))[0] for _ in range(3)]
        entries.append(r.choice((struct.unpack('<I', struct.pack('<f', r.uniform(0, 1)))[0], r.getrandbits(32))))
    return t.words(entries)


def njCnkSimplePlist(t):
    """njCnkSimplePlist runs deep: the blend, texture, material, start and strip routines are the programs' (store-queue
    blocks in the arena buffers of the buffer record). The lists have 1 to 4 chunks of the kinds blend, tiny (a plain
    texture, a bump one with its six more words, a bump-type texture with no bump bits followed by a strip), material
    (types 0x10 to 0x17), the strips 0x40, 0x41, 0x42 and 0x43 (flag bytes random: bits 0x1, 0x2, 0x4, 0x8, 0x20, 0x40,
    0x80), a cache chunk (the list ends there) and a use-the-cache chunk (a kept list is run), null types; near is 0 or
    not; nj_cnk_total is above or not above near; nj_flags has bits 9 and 11 set and clear; the intensity word and the
    bump flag are 0 or 1 (both) ; the light's ambient is 0, 0.5 or random."""
    k = _pk('njCnkSimplePlist', 400)
    r = t.rng
    vbuf = _setup(t, k)
    near = (0, 0, 1, 2, 3)[k % 5] if k < 20 else r.choice((0, 1, 5))
    t.poke32(PLIST_NEAR, near)
    t.poke32(PLIST_TOTAL, near + (2 if k % 4 else -1))
    raw = _build(t, k)
    plist = t.bytes(raw)
    return [plist, near, vbuf]


njCnkSimplePlist.calls = 400      # the lists are random: enough of them for every chunk kind and every branch

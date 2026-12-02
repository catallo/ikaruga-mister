"""tests for match/src/nj_cnk_simple_mnclip.c (tools/difftest.py; match/GUIDE.md says how they are written).

The near clips of the Simple multi-light chunk model. Their entries are the 64-byte screen-vertex buffer's (see
nj_cnk_simple_mpoly.py): zn (word 0) mostly over 1.0 and some behind the plane, x and y screen positions, 1/zn, the colour
words 4 to 7, the view-space x and y at 8 and 9, the normal at 10 and 11, junk after. The screen's scale and centre
(_nj_screen_: xad, yad, cx, cy) are random and the flags and the flat-model flag are set on some calls (the bit 16 that
drops the triangle, the flat colours). The colour floats the callers pass (fr4 to fr10) and the textured forms' u and v
(fr4 to fr9) are random; the textured forms' last two colour offsets are on the stack and are poked at 8CFF0000 (as
nj_cnk_mtex.py does for its NearClip).

Exact 1.0 is left out of every zn: the game's near clips read stack words they never write when a first or third vertex
has zn exactly 1.0 (match/GUIDE.md: uninitialised stack), as match/tests/nj_cnk_simple_pdb.py leaves out.

The textured NearClip's flat-model calls are left out too. With the flat flag set, the game's routine leaves the colour
words of the first two output vertices as its stack has them (the flat model takes its colour from the last vertex only),
and its stack frame sits 4 bytes away from ours, so those words differ between the two runs whatever the inputs: the
result there depends on the stack's leftovers, which our C cannot reproduce (match/GUIDE.md: uninitialised stack). The
flat flag is never set for that routine, so the instructions of its flat branch never run: UNREACHED names them.

The Diff near clip has the same flat-model junk (its first two vertices' colour words), so its calls leave the flat flag
clear too, and UNREACHED names its flat branch. That branch writes the third and fourth vertices' colour words from the
last vertex, with word 7 adding o2 (the game reads the stack word there, not o1).
"""
import struct

from common import ARENA

NJ_FLAGS, DRAW, CALC, SCREEN, FLAT = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80, 0x8C11EB08, 0x8C0DA478

# the flat branch (8C048B46-8C048C08: the last vertex's colour words, as the flat model takes them) runs only with the flat
# flag, which no call of this routine sets (see the module's text): the game's stack junk in the other vertices' colour words
FLAT_WHY = ('the flat-model branch ({}) runs only with the flat flag set, and those calls leave the game\'s stack junk in the '
            'first two vertices\' colour words (left out, see the module)')
UNREACHED = {'njCnkSimpleMultiTextureNearClip': FLAT_WHY.format('8C048B46-8C048C08'),
             'njCnkSimpleMultiTextureDiffNearClip': FLAT_WHY.format('8C0477B2-8C0478A0')}
STACK = 0x8CFF0000


def _k(t, n):
    """the call's scene number: drawn from the call's own random stream, so that a run and its rerun (difftest runs the
    routine again with fmac rounded) see the same calls"""
    return t.rng.randrange(n)


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _scene(t, k, fl_count, flat=True):
    """the scene: the draw and calc counts, the screen (xad, yad, cx, cy and their reciprocals), the flags (bit 16 on some
    calls), the flat flag (on some calls, if flat is allowed); returns the fl_count floats the callers pass (fr4 onwards)"""
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    xad, yad = r.uniform(100, 600), r.uniform(100, 600)
    for i, f in enumerate((xad, yad, r.uniform(100, 600), r.uniform(100, 400))):
        t.pokef(SCREEN + 4 * i, f)
    t.poke32(NJ_FLAGS, (r.getrandbits(32) & ~0x10000) | (0x10000 if k % 23 == 5 else 0))
    t.poke32(FLAT, 1 if flat and k % 7 == 3 else 0)
    t.ret = 'r0'
    return [t.f(0.2, 1.5) for _ in range(4)] + [t.f(-0.3, 0.6) for _ in range(fl_count - 4)]


def _zn(r):
    """a zn for a first or third vertex: in front, behind, or on the other side of 1.0 by a little; never exactly 1.0"""
    return r.choice((r.uniform(1.05, 40.0), r.uniform(0.05, 0.95), -r.uniform(0.05, 3.0)))


def _entry(r, zn):
    """one 64-byte entry with zn (the screen position and 1/zn as the vertex routine has them: here any values)"""
    w = [_fb(zn), _fb(r.uniform(-300, 900)), _fb(r.uniform(-300, 800)), _fb(r.choice((r.uniform(0.01, 2.0), -r.uniform(0.01, 1.0))))]
    w += [_fb(r.uniform(-1.5, 1.5)) for _ in range(4)]
    w += [_fb(r.uniform(-300, 300)), _fb(r.uniform(-300, 300))]
    w += [_fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
    w += [r.getrandbits(32) for _ in range(4)]
    return w


def _triangle(t, k):
    """three entries a, b, c in one buffer (16 words each, 64 bytes apart); their zn is all in front, all behind or a mix,
    at random, so every edge crossing comes up"""
    r = t.rng
    mode = k % 4
    words = []
    for _ in range(3):
        if mode == 0:
            zn = r.uniform(1.05, 40.0)
        elif mode == 1:
            zn = _zn(r)
        else:
            zn = r.choice((r.uniform(1.05, 40.0), _zn(r)))
        words.append(zn)
    entries = [_entry(r, z) for z in words]
    base = t.words(sum(entries, []))
    return [base, base + 64, base + 128]


def njCnkSimpleMultiPolygonNearClip(t):
    k = _k(t, 200)
    fl = _scene(t, k, 7)
    a, b, c = _triangle(t, k)
    return fl + [a, b, c, _align(t, 32 * 4)]


njCnkSimpleMultiPolygonNearClip.calls = 200


SCROLL_U, SCROLL_V = 0x8C0DA498, 0x8C0DA49C


def _stack(t, vals):
    """the caller's stack words (the float arguments past fr11) at the stack's top, as the test's entry sees them"""
    for i, v in enumerate(vals):
        t.poke32(STACK + 4 * i, _fb(v))


def _scroll(t, k):
    """the uv scroll (bit 17 on some calls) and the flags' bit 16 as _scene sets it: for the Env forms"""
    r = t.rng
    t.pokef(SCROLL_U, r.uniform(-50.0, 50.0))
    t.pokef(SCROLL_V, r.uniform(-50.0, 50.0))
    t.poke32(NJ_FLAGS, (r.getrandbits(32) & ~0x30000) | (0x20000 if k % 2 else 0) | (0x10000 if k % 23 == 5 else 0))


def _uv(t):
    """the textured forms' six uv floats (fr4 to fr9)"""
    return [t.f(-100.0, 1000.0) for _ in range(6)]


def _cut_tri(t, k):
    """_triangle with at least one vertex in front (zn over 1.0): the Clip strips call a near clip only then (their test
    of a triangle's vertices), and with none in front the game's routine writes nothing it sets (its stack junk)"""
    tri = _triangle(t, k)
    if any(struct.unpack_from('<f', t.mem, a - ARENA)[0] > 1.0 for a in tri):
        return tri
    base = tri[0]
    off = base - ARENA
    struct.pack_into('<f', t.mem, off, 2.5)
    return tri


def njCnkSimpleMultiTextureNearClip(t):
    k = _k(t, 200)
    fl = _scene(t, k, 8, flat=False)    # fl[0] m0 (fr10), fl[4] o0 (fr11); no flat calls (see the module's text)
    uv = _uv(t)
    _stack(t, [t.rng.uniform(-0.3, 0.6), t.rng.uniform(-0.3, 0.6)])     # o1, o2 on the stack
    return uv + [fl[0], fl[4]] + _cut_tri(t, k) + [_align(t, 64 * 5)]


def njCnkSimpleMultiTextureDiffNearClip(t):
    k = _k(t, 200)
    fl = _scene(t, k, 8, flat=False)    # fl[0] m0 (fr10), fl[1] m1 (fr11); no flat calls (see the module's text)
    uv = _uv(t)
    r = t.rng
    _stack(t, [r.uniform(0.2, 1.5), r.uniform(0.2, 1.5), r.uniform(-0.3, 0.6), r.uniform(-0.3, 0.6), r.uniform(-0.3, 0.6)])
    return uv + [fl[0], fl[1]] + _cut_tri(t, k) + [_align(t, 64 * 5)]


def njCnkSimpleMultiTextureEnvNearClip(t):
    k = _k(t, 200)
    fl = _scene(t, k, 8)                # m0, o0, o1, o2 in fr4 to fr7
    _scroll(t, k)
    return [fl[0], fl[4], fl[5], fl[6]] + _cut_tri(t, k) + [_align(t, 64 * 5)]


def njCnkSimpleMultiTextureDiffEnvNearClip(t):
    k = _k(t, 200)
    fl = _scene(t, k, 8)                # m0 to m3 in fr4 to fr7, o0 to o2 in fr8 to fr10
    _scroll(t, k)
    return fl[:4] + fl[4:7] + _cut_tri(t, k) + [_align(t, 64 * 5)]


njCnkSimpleMultiTextureNearClip.calls = 200
njCnkSimpleMultiTextureDiffNearClip.calls = 200
njCnkSimpleMultiTextureEnvNearClip.calls = 200
njCnkSimpleMultiTextureDiffEnvNearClip.calls = 200

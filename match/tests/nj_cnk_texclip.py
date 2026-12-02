"""tests for match/src/nj_cnk_texclip.c (tools/difftest.py; match/GUIDE.md says how they are written).

The screen vertices (colour bits, v, u, 1/zn, y, x) are made directly: 1/zn is in front of the near clip (0 < 1/zn <
1/n_clip), behind it, or negative; for njTextureNearClip3DP the case of the call (k mod 25) is how many of the three are in
front (0 to 3) and which, and for njTextureClip3DP the strips of 3 to 7 vertices mix them. The clip and the screen are
set; the blocks go to a 32-byte aligned arena buffer."""
import struct

CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08
COUNTS = {}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _scene(t):
    r = t.rng
    nclip = r.uniform(0.2, 4.0)
    for i, f in enumerate((r.uniform(80, 300), nclip)):
        t.pokef(CLIP + 4 * i, f)
    xad, yad = r.uniform(100, 600), r.uniform(100, 600)
    cx, cy = r.uniform(100, 600), r.uniform(100, 400)
    for i, f in enumerate((xad, yad, cx, cy, 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    return nclip


def _f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def _vtx(r, nclip, inside):
    nclip = _f32(nclip)
    lim = _f32(1.0 / nclip)
    if inside == 3:                  # exactly on a limit: not in front
        return struct.pack('<I5f', r.getrandbits(32), r.uniform(0, 1), r.uniform(0, 1), r.choice((0.0, lim)),
                           r.uniform(0, 480), r.uniform(0, 640))
    if inside == 1:
        ooz = r.uniform(lim * 0.05, lim * 0.95)
    elif inside == 0:
        ooz = r.choice((r.uniform(lim * 1.05, lim * 5), r.uniform(-1, -0.01)))
    else:
        ooz = r.uniform(lim * 1.05, lim * 2)
    return struct.pack('<IfffffI'[:7] if False else '<I5f', r.getrandbits(32), r.uniform(0, 1), r.uniform(0, 1), ooz,
                       r.uniform(0, 480), r.uniform(0, 640))


def njTextureNearClip3DP(t):
    k = _k('njTextureNearClip3DP')
    r = t.rng
    nclip = _scene(t)
    pattern = [(1, 1, 1), (0, 1, 1), (1, 0, 1), (1, 1, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 1), (1, 1, 1)][k % 9]
    if k >= 18:
        pattern = r.choice(((1, 1, 0), (0, 1, 2), (2, 1, 1), (1, 2, 2), (2, 2, 1), (0, 0, 1)))
    vs = [t.bytes(_vtx(r, nclip, p)) for p in pattern]
    t.ret = 'r0'
    return vs + [_align(t, 32 * 5)]


def njTextureClip3DP(t):
    k = _k('njTextureClip3DP', 60)
    r = t.rng
    nclip = _scene(t)
    n = 2 if k == 3 else r.randrange(3, 8)
    ins = [r.choice((1, 1, 1, 0, 2, 3)) if k % 2 else r.choice((1, 1, 0, 3)) for _ in range(n)]
    if k % 5 == 0:
        ins = [1] * n
    buf = t.bytes(b''.join(_vtx(r, nclip, p) for p in ins))
    t.ret = 'r0'
    return [buf, n, _align(t, 32 * 40)]


njTextureClip3DP.calls = 60


UNREACHED = {
    'njTextureNearClip3DP': 'the unsigned-integer-to-float and float-to-unsigned adjustments (adding or subtracting 2^32 when the '
                            'value is negative or past 2^31): the colour bytes are extu.b results, 0 to 255, and the '
                            'interpolated bytes are between them, so neither adjustment can apply (8C057230.. and 8C057346..)',
}

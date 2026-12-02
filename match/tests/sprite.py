"""tests for match/src/sprite.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls, _flags

BANKS = 0x8C1E3C44              # 0x40 bytes a bank: +0x30 its sprite sets (8 bytes each), +0x34 its texture list
NJ_SCREEN = 0x8C11EB08          # Ninja's _nj_screen_: +8 cx, +0xC cy, +0x1C ax, +0x20 ay
COLOR_A, COLOR_B = 0x8C0DD998, 0x8C0DD99C
SPRITE_TEX, DRAW_BLEND, SPRITE_DRAW_POS, TRANSLATION_ROT = 0x8C07B044, 0x8C07AFB0, 0x8C07C5F0, 0x8C0796B8
NJ_CALC_SCREEN, NJ_PUSH, NJ_POP, NJ_UNIT_ROT, NJ_ROTATE_Z, NJ_SCALE, NJ_DRAW_TEXTURE_3D = (
    0x8C03C600, 0x8C05A460, 0x8C05A2DC, 0x8C05D278, 0x8C05AAD0, 0x8C05AB6C, 0x8C056D00)

SIGS = {
    'njTextureFilterMode': 'i', 'draw_fog': 'i', 'njColorBlendingMode': 'ii',
    'njSetTexture': 'p>i', 'njSetTextureNum': 'i>i',
}


def _fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def draw_blend(t):
    t.shallow = True
    return [_flags(t) & ~0x07000000 | t.u32(0, 7) << 24]


def sprite_tex(t):
    t.shallow = True
    bank, sets = t.u32(0, 15), t.u32(1, 4)
    rows = b''.join(struct.pack('<II', t.u32(0, 200), t.words([t.rng.getrandbits(32), t.buf(0x60)]))
                    for _ in range(sets))
    t.poke32(BANKS + 0x40 * bank + 0x30, t.bytes(rows))
    t.ret = 'r0'
    flags = t.rng.getrandbits(32)
    if t.u32(0, 1):
        flags &= ~0x00800000
    return [flags, bank << 16 | t.u32(0, sets - 1) << 8 | t.u32(0, 255)]


def _quad(t):
    """a sprite's four corners: x, y, z, u, v, colour"""
    return t.bytes(b''.join(struct.pack('<5fI', t.rng.uniform(-64.0, 64.0), t.rng.uniform(-64.0, 64.0), 0.0,
                                        t.rng.random(), t.rng.random(), 0xFFFFFFFF) for _ in range(4)))


def _angle(t):
    return t.rng.choice((0, 0, t.rng.randrange(0x10000), t.rng.randrange(-0x8000, 0x8000) & 0xFFFFFFFF))


def _colors(t):
    t.poke32(COLOR_A, t.rng.getrandbits(32))
    t.poke32(COLOR_B, t.rng.getrandbits(32))


def sprite_draw_3d(t):
    c = _Calls(t)
    q = _quad(t)
    c.replace(SPRITE_TEX, 'ii', q, 1)
    c.replace(NJ_PUSH, '', 0, 2)
    c.replace(NJ_UNIT_ROT, 'p', 0, 3)
    c.replace(NJ_ROTATE_Z, 'pi', 0, 4)
    c.replace(NJ_SCALE, 'pfff', 0, 5)
    c.replace(DRAW_BLEND, 'i', 0, 6)
    c.replace(NJ_DRAW_TEXTURE_3D, 'pii', 0, 7, mem=[(0, 4, 0x14, 0x18)])       # with the corners' colours then
    c.replace(NJ_POP, '', 0, 8)
    _colors(t)
    flags = _flags(t)
    if t.u32(0, 1):
        flags &= ~0x100
    scale = t.floats(2, 0.25, 4.0) if t.u32(0, 2) else 0
    t.ret = 'r0'
    return [flags, t.rng.getrandbits(32), scale, _angle(t)]


def _here(t):
    """translation_rot gives a place, njCalcScreen its screen position; sprite_draw_pos notes what it is given"""
    c = _Calls(t)
    scale = t.floats(2, 0.25, 4.0) if t.u32(0, 2) else 0
    place = [_fbits(t.rng.uniform(-100.0, 100.0)) for _ in range(3)]
    c.replace(TRANSLATION_ROT, 'p', 0, 1, put=[(0, place)])
    c.replace(NJ_CALC_SCREEN, 'ppp', 0, 2, mem=[(0, 3, 0, 4)],
              put=[(1, [_fbits(t.rng.uniform(0.0, 640.0))]), (2, [_fbits(t.rng.uniform(0.0, 480.0))])])
    c.replace(SPRITE_DRAW_POS, 'ii-i', t.u32(0, 1), 3, mem=[(2, 5 if scale else 3, 0, 4)])
    return [_flags(t) & ~6 | t.u32(0, 3) << 1, t.rng.getrandbits(32), scale, _angle(t)]


def sprite_draw_here(t):
    return _here(t)


def sprite_draw_here_nearer(t):
    return [t.f(-50.0, 50.0)] + _here(t)


def sprite_draw_here_z(t):
    return [t.f(0.0, 2.0)] + _here(t)


def _screen(t):
    for off in range(0, 0x30, 4):
        t.pokef(NJ_SCREEN + off, t.rng.uniform(0.5, 2.0))
    t.pokef(NJ_SCREEN + 8, t.rng.choice((320.0, 240.0, t.rng.uniform(100.0, 400.0))))
    t.pokef(NJ_SCREEN + 12, t.rng.choice((240.0, 320.0, t.rng.uniform(100.0, 400.0))))
    t.pokef(NJ_SCREEN + 0x1C, t.rng.choice((1.0, 0.75, t.rng.uniform(0.5, 2.0))))
    t.pokef(NJ_SCREEN + 0x20, t.rng.choice((1.0, 0.75, t.rng.uniform(0.5, 2.0))))


def _maker(t):
    """a quad maker's arguments: a position with a scale, an angle (0 one time in two), the corners, where to
    put them, a colour"""
    _screen(t)
    pos = t.bytes(struct.pack('<5f', t.rng.uniform(0.0, 640.0), t.rng.uniform(0.0, 480.0), t.rng.uniform(1.0, 2.0),
                              t.rng.uniform(0.25, 4.0), t.rng.uniform(0.25, 4.0)))
    t.ret = 'r0'
    return [pos, _angle(t), _quad(t), t.buf(0x60), t.rng.getrandbits(32)]


def sprite_quad_field(t):
    return _maker(t)


def sprite_quad_field_scaled(t):
    return _maker(t)


def sprite_quad_aspect(t):
    return _maker(t)


def sprite_quad_size(t):
    return _maker(t)


def sprite_quad_pos(t):
    return _maker(t)


def sprite_quad_plain(t):
    return _maker(t)


def sprite_quad_aspect_scaled(t):
    return _maker(t)


def sprite_quad_size_scaled(t):
    return _maker(t)


def sprite_quad_pos_scaled(t):
    return _maker(t)

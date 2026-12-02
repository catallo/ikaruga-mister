"""tests for match/src/wave_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njSin': 'i>f', 'njCos': 'i>f', 'syFree': 'p', 'syMalloc': 'i>p',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njTranslateEx': 'p', 'njRotateX': 'pi',
    'njRotateY': 'pi', 'njRotateZ': 'pi', 'njScaleEx': 'p', 'draw_blend': 'i', 'sprite_tex': 'ii>p',
    'njTextureClampMode': 'i', 'njDrawTexture3DExStart': 'i', 'njDrawTexture3DExSetData': 'pi',
    'njDrawTexture3DExEnd': '',
}
CAM = 0x8C1E7E90
STACK = 0x8CFF0000                        # the test's stack top: a routine's frame lies just below it


def _wave_fields(t, count, dying=0):
    """the wave's work (its 0x18 header first): count segments, the flags, and numbers the tests choose"""
    f = t.rng.uniform
    pos = t.floats(3, -30, 30)
    b = bytearray(0x68)
    b[0] = count
    b[1] = t.rng.choice((0, 1, 2, 3, 4, 5, 6, 7))
    b[2] = 2 * count + 2
    b[3] = t.rng.choice((0, 3, 0xFF, 0xFA, 0xF8, 5, 100, 200))
    b[4] = t.rng.choice((0, 5, 0xFB, 0xF6, 0xFF, 3, 0x80, 0x0A))
    struct.pack_into('<H', b, 6, t.rng.choice((0, 1, 3, 50)))
    struct.pack_into('<H', b, 8, t.rng.choice((0, 2, 5, 60, 100)))
    struct.pack_into('<i', b, 0xC, 0x10000 // count)
    struct.pack_into('<I', b, 0x10, pos)
    struct.pack_into('<3f', b, 0x14, f(-30, 30), f(-30, 30), f(-30, 30))
    struct.pack_into('<3i', b, 0x20, t.rng.randint(-0x8000, 0x7FFF), t.rng.randint(-0x8000, 0x7FFF), t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<2f', b, 0x2C, f(0.5, 2), f(0.5, 2))
    struct.pack_into('<2f', b, 0x38, f(0.8, 1.2), f(0.8, 1.2))
    struct.pack_into("<f", b, 0x40, t.rng.choice((0.0, 4.0, 10.0, 1.0, -1.0)))
    struct.pack_into('<f', b, 0x44, t.rng.choice((0.0, -0.5, 0.5, -1.0)))
    struct.pack_into('<f', b, 0x4C, t.rng.choice((0.0, 8.0, 12.0, 3.0)))
    struct.pack_into('<f', b, 0x50, t.rng.choice((0.0, -0.5, 0.25, -1.0)))
    struct.pack_into('<f', b, 0x58, t.rng.choice((0.0, 0.5, 0.99, 0.5, 1.5)))
    struct.pack_into('<f', b, 0x5C, t.rng.choice((0.6, 0.6, 0.0, 0.1, -0.1)))
    struct.pack_into('<I', b, 0x60, t.rng.getrandbits(32))
    struct.pack_into('<I', b, 0x64, t.buf((2 * count + 2) * 0x18))
    return b


def wave_end(t):
    hdr = t.bytes(bytes(0x18))
    b = bytearray(0x68)
    struct.pack_into('<I', b, 0x64, t.buf(0x40))
    t.bytes(bytes(b))
    return [hdr + 0x18]


def wave_build(t):
    count = t.u32(1, 6)
    b = _wave_fields(t, count)
    w = t.bytes(bytes(b))
    return [w]


def wave_update(t):
    count = t.u32(1, 4)
    b = _wave_fields(t, count)
    if t.u32(0, 3) == 0:                # a zero step at zero alpha, past the duration
        b[3] = 0
        b[4] = 0
        struct.pack_into('<H', b, 6, 0)
        struct.pack_into('<H', b, 8, 5)
    if t.u32(0, 3) == 0:                # the outer radius below 0 with no change: the clamp leaves it alone unless 0
        struct.pack_into('<ff', b, 0x40, -2.0, t.rng.choice((0.0, 0.5)))
        struct.pack_into('<f', b, 0x4C, -1.0)
        struct.pack_into('<f', b, 0x50, t.rng.choice((0.0, -0.5)))
    if t.u32(0, 2) == 0:                # the radii near 0 that the update clamps
        struct.pack_into('<ff', b, 0x40, -1.0, 0.0)
        struct.pack_into('<f', b, 0x44, t.rng.choice((-0.5, 0.25)))
        struct.pack_into('<f', b, 0x50, -0.5)
    w = t.bytes(bytes(b))
    return [w]


def wave_draw(t):
    t.shallow = True
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)     # StageCam.dist
    t.poke32(CAM, cam)
    count = t.u32(1, 3)
    b = _wave_fields(t, count)
    w = t.bytes(bytes(b))
    return [w]


def wave_create(t):
    count = t.u32(1, 4)
    spec = bytearray(0x34)
    struct.pack_into('<I', spec, 0x00, t.floats(3, -30, 30))
    struct.pack_into('<I', spec, 0x04, t.words([t.rng.randint(-0x8000, 0x7FFF) for _ in range(3)]))
    struct.pack_into('<I', spec, 0x08, t.floats(2, 0.5, 2))
    struct.pack_into('<I', spec, 0x0C, t.floats(2, 0.8, 1.2))
    struct.pack_into('<IIIIII', spec, 0x10, *[struct.unpack('<I', struct.pack('<f', t.rng.uniform(-2, 12)))[0] for _ in range(6)])
    struct.pack_into('<III', spec, 0x28, t.rng.getrandbits(32), t.rng.choice((0x21, 0x0)), 0)
    spec[0x2C] = t.rng.choice((0, 1, 2, 3, 4, 5, 6, 7))
    struct.pack_into('<h', spec, 0x2E, t.rng.choice((0, 5, -5, 3, -3)))
    spec[0x30] = t.rng.choice((0, 3, 255, 100))
    struct.pack_into('<H', spec, 0x32, t.rng.choice((0, 2, 40)))
    s = t.bytes(bytes(spec))
    return [s, count]


def wave_spawn(t):
    t.ret = None
    for a in range(STACK - 0x100, STACK, 4):                   # junk where the routine's frame is: a zeroed array must be zeroed
        t.poke32(a, t.rng.getrandbits(32) | 1)
    rot = t.words([t.rng.randint(-0x8000, 0x7FFF) for _ in range(3)]) if t.u32(0, 1) else 0
    return [t.u32(0, 255), t.floats(3, -30, 30), rot, t.u32(1, 4), t.f(0.5, 2.0), t.f(0.8, 1.2), t.f(0.0, 12.0)]

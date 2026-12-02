"""tests for match/src/body.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
SIGS = {'task_create': 'ppii>p', 'obj_make': 'ppiiiii', 'obj_init': 'piiiii', 'FUN_8c08a3e8': 'ppiiiii',
        'FUN_8c08a394': 'piiiii', 'part_init': 'ippiii'}


def lbeam_make(t):
    t.ret = None
    return [t.f(0.0, 2.0), t.u32(0, 255), t.u32(0, 255), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF),
            t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF), t.u32(0, 255)]


def lbeam_make_full(t):
    t.ret = None
    return [t.u32(0, 255), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF)]


def lbeam_make_half(t):
    t.ret = None
    return [t.u32(0, 255), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF)]


def _src(t):
    """the 6 numbers of a part's source and its byte 0x38 (the sprite: 0x35 or 0x36)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    b[0x38] = t.u32(0, 1)
    return t.bytes(bytes(b))


def part_init(t):
    t.shallow = True
    t.ret = None
    return [t.u32(0, 1), t.buf(0x7C), _src(t), t.u32(0, 3), t.u32(0, 9), t.u32(0, 0xFFFF)]


def part_make(t):
    t.shallow = True
    t.ret = None
    return [t.buf(0x7C), _src(t), t.u32(0, 3), t.u32(0, 9), t.u32(0, 0xFFFF)]


def part_setup(t):
    t.shallow = True
    t.ret = None
    return [t.buf(0x7C), _src(t), t.u32(0, 3), t.u32(0, 9), t.u32(0, 0xFFFF)]


def part_move(t):
    t.ret = None
    return [t.floats(7, -30.0, 30.0)]

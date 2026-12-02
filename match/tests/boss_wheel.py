"""tests for match/src/boss_wheel.c (tools/difftest.py; match/GUIDE.md says how they are written). The wheel's work (its
angle at +0x20, its arms' radii at +0x18C, offsets at +0x1F0, flags at +0x184) is built here. The matrix calls and the
burst and sound are shallow (noted, not run); njCalcPointEx is a recorder that writes the point the matrix would give."""
import struct

from model import _Calls

FUN_8C0BBF74 = 0x8C0BBF74                                    # the shot makers of the wheel (recorders in the state machine)
FUN_8C0BC138 = 0x8C0BC138
RAND16 = 0x8C079530
CALC_POINT = 0x8C03C5E4                                       # njCalcPointEx: a recorder that writes the point the test chooses
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'b12', 'njRotateX': 'ii', 'njRotateY': 'ii',
    'njRotateZ': 'ii', 'njSetMatrix': 'ib64', 'njGetMatrix': 'p', 'njTranslate': 'ifff', 'point_to_field': 'b12p',
    'model_draw': 'ii', 'motion_last': 'ii>f', 'model_draw_nodes_motion': 'fiippi',
    'njCalcPointEx': 'b12p', 'bullet_burst_b': 'b12b12cff', 'snd_shot_play': 'b12h',
    'FUN_8c0bbf74': 'ipiif', 'FUN_8c0bc138': 'iipiif',
}
UNREACHED = {'boss_wheel_steps': 'the state is an unsigned byte, extended first, so the test for a negative state (8C0B9D52) never holds'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _wheel(t, arm):
    """the wheel's work (0x210 bytes): its angle (+0x20), its arm's radius (+0x18C), offset (+0x1F0) and flag (+0x184)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x210))
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<5f', b, 0x18C, *[t.rng.uniform(-10, 30) for _ in range(5)])
    struct.pack_into('<5f', b, 0x1F0, *[t.rng.uniform(-20, 20) for _ in range(5)])
    b[0x184 + arm] = 1
    return t.bytes(bytes(b))


def boss_wheel_burst(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    arm = k % 5
    c = _Calls(t)
    c.replace(CALC_POINT, '--', mem=[(0, 3, 0, 4)], put=((1, [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-40, 40)))[0]
                                             for _ in range(3)]),))
    return [_wheel(t, arm), arm]


# -- boss_wheel_draw --------------------------------------------------------------------------------------------------
def _core(t, flag):
    """the core (0x380 bytes, a BossCore): its flag at +0x26, its matrix at +0xB4 (16 floats)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    b[0x26] = flag
    struct.pack_into('<16f', b, 0xB4, *[t.rng.uniform(-2, 2) for _ in range(16)])
    return t.bytes(bytes(b))


def boss_wheel_draw(t):
    """the core's flag is off on 3 of the 25 calls (nothing is drawn); the point matrices are got on the odd ones; the
    arms are lit on two of every three, and their radii are over 16 on every other one, so both sides of each test run.
    The core's matrix, the points, the arms' nodes and everything the calls take are shallow (noted, not run)."""
    t.ret = None
    t.shallow = True
    k = (_next() - 1) % 25
    core = _core(t, 0 if k % 8 == 7 else 1)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7BC))
    struct.pack_into('<I', b, 0x00, core)
    struct.pack_into('<i', b, 0x18, t.rng.randint(-0x8000, 0x7FFF))                     # the turn
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x7FFF))                     # the angle
    for i in range(5):
        b[0x184 + i] = 1 if (k + i) % 3 else 0
        struct.pack_into('<f', b, 0x18C + 4 * i, t.rng.uniform(-10, 16) if (k + i) % 2 else t.rng.uniform(16.5, 30))
    struct.pack_into('<5f', b, 0x1A0, *[t.rng.uniform(-3000, 3000) for _ in range(5)])  # the arms' x turns
    struct.pack_into('<5f', b, 0x1F0, *[t.rng.uniform(-20, 20) for _ in range(5)])      # the arms' offsets
    struct.pack_into('<5I', b, 0x208, *[t.rng.getrandbits(32) for _ in range(5)])       # the arms' nodes
    b[0x3B1] = k % 2
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return [hdr + 0x18]


# -- boss_wheel_burst -------------------------------------------------------------------------------------------------
# -- boss_wheel_steps -------------------------------------------------------------------------------------------------
# The calls in turn: (state, count, timer, the core's angle, or None for a random one). Every test of the state
# machine goes both ways over them: 0, the core's angle past 0x6000 or not; 1, the 16th frame's count with the timer
# under 3, over 3, and at 20 (ending at 21); 2, the count at 64 and under; 3, every 100th count (rand16's bit picks the
# sign), 200, and not, the timer ending at 3; 4, the count at 0x80 and not; 5, the timer under 2, at 2, over 2, and at
# 19 (ending at 20); 9, past 5. Calls 20 to 24 are random.
_STEPS = [
    (0, 0, 0, 0x6001), (0, 0, 0, -0x1234),
    (1, 0x20, 0, None), (1, 0x20, 5, None), (1, 0x20, 20, None), (1, 0x21, 0, None),
    (2, 64, 0, None), (2, 10, 0, None),
    (3, 100, 0, None), (3, 200, 2, None), (3, 7, 0, None), (3, 0, 1, None),
    (4, 0x80, 0, None), (4, 0x7F, 0, None),
    (5, 0x30, 0, None), (5, 0x30, 3, None), (5, 0x30, 2, None), (5, 0x30, 19, None), (5, 0x31, 0, None),
    (9, 0x12, 0, None),
]


def boss_wheel_steps(t):
    """the state machine: the state, count, timer and angle of the call's entry in _STEPS; rand16's bit (the call's
    parity) sets the sign of the arms' turn (its recorder's result)"""
    t.ret = None
    k = (_next() - 1) % 25
    c = _Calls(t)
    c.replace(FUN_8C0BBF74, 'ipiif')
    c.replace(FUN_8C0BC138, 'iipiif')
    c.replace(RAND16, '', ret=k % 2)
    if k < len(_STEPS):
        state, count, timer, angle = _STEPS[k]
    else:
        state = t.rng.choice((0, 1, 2, 3, 4, 5, 9))
        count = t.rng.getrandbits(8)
        timer = t.rng.choice((0, 2, 3, 4, 20, 21))
        angle = None
    if angle is None:
        angle = t.rng.randint(-0x8000, 0x7FFF)
    core = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    struct.pack_into('<i', core, 0x20, angle)
    core_addr = t.bytes(bytes(core))
    wheel = bytearray(t.rng.getrandbits(8) for _ in range(0x210))
    struct.pack_into('<I', wheel, 0x00, core_addr)
    struct.pack_into('<B', wheel, 0x0B, state)
    struct.pack_into('<B', wheel, 0x0C, count)
    struct.pack_into('<H', wheel, 0x12, timer)
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(wheel))
    return [hdr + 0x18]

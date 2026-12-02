"""tests for match/src/mark.c (tools/difftest.py; match/GUIDE.md says how they are written). A mark's work is 0xC bytes
(its state, flag, angle and count) with its task header before it. mark_make's task_create is a recorder (its arguments
noted, the work it gives back is junk); mark_draw's callees are shallow (noted with their arguments); mark_update runs
as the game's, with the stage's floats and the frame counter poked."""
import struct

from model import _Calls

SIGS = {
    'task_create': 'ppii>p', 'njTranslate': 'ifff', 'njRotateY': 'ii', 'model_draw': 'ii>i',
    'njPushMatrixEx': '', 'njPopMatrixEx': '',
}
TASK_CREATE = 0x8C079314
STAGE_SECTION, STAGE_FLOAT40, STAGE_PLACE = 0x8C1E7D39, 0x8C1E7D64, 0x8C1E7E7C
G_FRAME_RUN = 0x8C174E04


def _work(t, state, flag, angle, count):
    """a mark's work: its state, flag, angle and count, with junk in the pad and a task header before it; returns its
    address"""
    w = struct.pack('<BB2xi', state, flag, angle) + struct.pack('<i', count)
    return t.bytes(bytes(0x18) + w) + 0x18


_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25


def mark_draw(t):
    t.shallow = True
    t.ret = None
    t.pokef(STAGE_PLACE, t.rng.choice((100.0, 300.0, 534.0, 534.9, 535.0, 600.0, 1000.0, 2000.0,
                                       t.rng.uniform(-3000.0, 9000.0))))
    t.poke8(STAGE_SECTION, t.rng.choice((0, 1, 2, 2, 3)))
    angle = t.rng.randrange(-2 ** 31, 2 ** 31)
    return [t.bytes(bytes(0x18) + struct.pack('<B3xi4x', t.rng.randrange(256), angle) + bytes(4)) + 0x18]


_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25


# (state, flag, count, frame, the stage float): by call, the 25 calls of mark_update; state 2 with the frame on an eighth
# swings, the count at either end toggling the flag; state 1 waits for the float to pass 650
UPDATE_CASES = [
    (0, 0, 0, 0, 0.0), (1, 0, 0, 0, 651.0), (1, 1, 5, 0, 650.0), (1, 0, 0, 0, 1000.0), (3, 0, 0, 0, 0.0),
    (4, 1, -128, 8, 0.0), (2, 0, 127, 8, 0.0), (2, 0, 128, 8, 0.0), (2, 1, -127, 16, 0.0), (2, 1, -128, 16, 0.0),
    (2, 0, -5, 3, 0.0), (2, 1, 0, 24, 0.0), (2, 0, -128, 0, 0.0), (2, 1, 128, 8, 0.0), (2, 0, 0, 1000, 0.0),
    (2, 1, 5, 5, 0.0), (2, 0, 64, 40, 0.0), (1, 1, 9, 16, 649.0), (2, 1, -64, 32, 0.0), (2, 0, 1, 8, 0.0),
    (2, 1, 127, 56, 0.0), (2, 0, -1, 64, 0.0), (2, 1, -1, 72, 0.0), (0, 1, 3, 0, 0.0), (2, 0, 126, 16, 0.0),
]


def mark_update(t):
    """the state, flag, count and frame by call (UPDATE_CASES); the stage's float (+0x40) and the frame counter are
    poked from them, the angle is random"""
    t.ret = None
    state, flag, count, frame, place = UPDATE_CASES[_next()]
    t.poke32(G_FRAME_RUN, frame)
    t.pokef(STAGE_FLOAT40, place)
    angle = t.rng.randrange(-2 ** 31, 2 ** 31)
    return [_work(t, state, flag, angle, count)]


def mark_make(t):
    t.ret = None
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(12))) + 0x18
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    return []

"""tests for match/src/ramp.c (tools/difftest.py; match/GUIDE.md says how they are written). The ramp's and the bar's
draws are shallow (the models and the matrix are noted, not run); the bar's work is built here (its state, its models,
its place and speed); the stage's position is poked (stage_state_q's +0x40); the task calls are recorders."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
STAGE_POS = 0x8C1E7D64                                         # stage_state_q +0x40: the stage's position
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njTranslateEx': 'p', 'model_draw': 'ii',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _bar(t, state, speed, z, frm, to):
    """a bar's work (0x14 bytes) with its header before it: state, its first and last models, its place, speed"""
    hdr = bytearray(0x18)
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x14))
    struct.pack_into('<BBB', b, 0, state, frm, to)
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), z)
    struct.pack_into('<f', b, 0x10, speed)
    t.bytes(bytes(b))
    return addr + 0x18


# -- ramp_draw --------------------------------------------------------------------------------------------------
def ramp_draw(t):
    t.ret = None
    t.shallow = True
    return [t.buf(4)]


# -- ramp_update ------------------------------------------------------------------------------------------------
def ramp_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    t.pokef(STAGE_POS, (600.0, 400.0, 500.0, 500.5, 501.0)[k % 5])  # past 500 ends it; 500 exactly does not
    return [t.buf(4)]


# -- ramp_bar_draw ----------------------------------------------------------------------------------------------
def ramp_bar_draw(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    frm, to = ((0, 7), (4, 7), (7, 7), (5, 3), (0, 0), (4, 8))[k % 6]
    return [_bar(t, 0, 0.0, t.rng.uniform(-150, 150), frm, to)]


# -- ramp_bar_update --------------------------------------------------------------------------------------------
def ramp_bar_update(t):
    t.ret = None
    k = _next() - 1
    t.pokef(STAGE_POS, (300.0, 800.0, 600.0, 700.0, 800.0, 300.0, 600.0, 700.0)[k % 8])   # 700 exactly: not past it
    state, speed = ((0, 0.1), (0, 0.5), (0, 0.7), (1, 0.0), (1, 0.0), (2, 0.3), (3, 0.2))[k % 7]
    z = (-120.0, 150.0, 159.9, 160.5, -120.0, 160.0)[k % 6]     # 160 exactly: not past it (with speed 0 it stays)
    return [_bar(t, state, speed, z, 0, 7)]


# -- ramp_make --------------------------------------------------------------------------------------------------
def ramp_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(0x18 + 0x14)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 4 == 3 else arm + 0x18)
    return []

"""tests for match/src/wheel_fx.c (tools/difftest.py; match/GUIDE.md says how they are written). The wheel's work
(0x7BC bytes, its task header before it, junk as the board's is) is built here with its phase, flags and matrices; a glow's
work (0x14 bytes) points at it. The task, spin and piece makes are recorders (_Calls) that note their arguments; the draws'
matrix and sprite calls are shallow (noted). g_frame_run's bit 0 is poked for the sparks."""
import struct

from model import _Calls

G_FRAME_RUN = 0x8C174E04
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
SPIN_CREATE = 0x8C08D804
PIECE_SPAWN = 0x8C08C4F4
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'ip', 'sprite_draw_here': 'iib8i', 'rand_f': '>f',
    'task_create': 'ppii>p', 'task_end': 'p', 'spin_create': 'ifffpppii>p', 'piece_spawn': 'cppff',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _wheel(t, dying=0, phase=0, b6=0):
    """the wheel's work (0x7BC bytes) with its task header (dying at +1); its byte 5 (phase), 6 and 0x3B1 set; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7BC))
    b[1] = dying
    b[0x18 + 5] = phase
    b[0x18 + 6] = b6
    return t.bytes(bytes(b)) + 0x18


def _glow(t, wheel, alpha, state, sprite, size, scale):
    """a glow's work (0x14 bytes): the wheel, alpha, state, sprite, size, scale"""
    return t.bytes(struct.pack('<IBB2xiff', wheel, alpha, state, sprite, size, scale))


# -- wheel_glow_draw --------------------------------------------------------------------------------------------
def wheel_glow_draw(t):
    t.ret = None
    t.shallow = True
    k = _next()
    wheel = _wheel(t)
    glow = _glow(t, wheel, (0, 7, 128, 255)[k % 4], 0, (0x11901, 0x11603, 0x20005)[k % 3],
                 (0.0, 0.5, 1.0)[k % 3], t.rng.uniform(-1.0, 3.0))
    return [glow]


# -- wheel_glow_update ------------------------------------------------------------------------------------------
def wheel_glow_update(t):
    t.ret = None
    k = _next()
    _Calls(t).replace(TASK_END, 'p')
    dying = 1 if k % 7 == 6 else 0
    wheel = _wheel(t, dying, 0, (0, 0, 1, 0)[k % 4])
    state = (0, 0, 0, 1, 1, 2)[k % 6]
    alpha = (0, 100, 250, 255, 20, 21, 60)[k % 7]
    size = (0.0, 0.5, 0.999, 1.0, 1.5)[k % 5]
    return [_glow(t, wheel, alpha, state, 0x10A00, size, 1.0)]


# -- wheel_glow_make --------------------------------------------------------------------------------------------
def wheel_glow_make(t):
    t.ret = None
    k = _next()
    arm = t.buf(0x18 + 0x14)                                  # the task header (end at +0xC), then the glow's work
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    return [_wheel(t), 0x10A00 + k % 3, t.f(-2.0, 2.0)]


# -- wheel_sparks -----------------------------------------------------------------------------------------------
def wheel_sparks(t):
    t.ret = None
    k = _next()
    _Calls(t).replace(SPIN_CREATE, 'ifffpppii>p')
    t.poke32(G_FRAME_RUN, (t.u32(0, 1) & ~1) | (1 if k % 3 == 0 else 0))
    return [_wheel(t)]


# -- wheel_pieces -----------------------------------------------------------------------------------------------
def wheel_pieces(t):
    t.ret = None
    _Calls(t).replace(PIECE_SPAWN, 'cppff')
    return [_wheel(t)]


# -- wheel_watch_update -----------------------------------------------------------------------------------------
def wheel_watch_update(t):
    t.ret = None
    k = _next()
    _Calls(t).replace(TASK_END, 'p')
    wheel = _wheel(t, 0, (0, 3, 7, 8, 9, 200)[k % 6])
    return [t.bytes(struct.pack('<I', wheel))]


# -- wheel_watch_make -------------------------------------------------------------------------------------------
def wheel_watch_make(t):
    t.ret = 'r0'
    k = _next()
    arm = t.buf(0x18 + 4)
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    return [_wheel(t)]

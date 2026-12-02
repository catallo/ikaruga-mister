"""tests for match/src/boss_hit.c (tools/difftest.py; match/GUIDE.md says how they are written). The wheel's work (its
header with the dying flag, its hit flag at +0x0A, its place at +0x2C) and the hit's work (the wheel's pointer) are built
here; the camera's distance is poked. The draw's matrix calls and the hit list are shallow (noted, not run); the task
calls are recorders (_Calls)."""
import struct

from model import _Calls
from common import ARENA

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'hit_list_add': 'ip',
    'task_create': 'ppii>p', 'task_end': 'p',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _camera(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def _wheel(t, hit_on, dying):
    """a wheel's work: its task header (dying at +1) before it; its hit flag at +0x0A and its place at +0x2C"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x210))
    struct.pack_into('<B', b, 0x0A, hit_on)
    struct.pack_into('<3f', b, 0x2C, t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), t.rng.uniform(-40, 40))
    t.bytes(bytes(b))
    return addr + 0x18


def _hit(t, wheel):
    """the hit object's work: the wheel's pointer"""
    return t.bytes(struct.pack('<I', wheel))


# -- boss_hit_draw ----------------------------------------------------------------------------------------------
def boss_hit_draw(t):
    t.ret = None
    t.shallow = True
    _camera(t)
    k = _next() - 1
    w = _wheel(t, 1, 0)
    return [_hit(t, w + (k % 2) * 0)]


# -- boss_hit_update --------------------------------------------------------------------------------------------
def boss_hit_update(t):
    t.ret = None
    k = _next() - 1
    _Calls(t).replace(TASK_END, 'p')
    w = _wheel(t, 0 if k % 3 == 0 else 1, 1 if k % 4 == 1 else 0)
    return [_hit(t, w)]


# -- boss_hit_make ----------------------------------------------------------------------------------------------
def boss_hit_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(4)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm)
    w = _wheel(t, 1, 0)
    return [w]

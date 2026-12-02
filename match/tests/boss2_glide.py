"""tests for match/src/boss2_glide.c (tools/difftest.py; match/GUIDE.md says how they are written). The gliding
piece's update runs deep (its task end, sound and area are recorders); its draw is shallow (the matrix calls, the
model and the camera's distance are noted); its maker runs with task_create a recorder that gives back a work."""
import struct

from model import _Calls
from common import ARENA

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
SND_MIDI_PLAY = 0x8C07DD44
AREA_ADD = 0x8C08B0A4
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'pi', 'njRotateY': 'pi',
    'model_draw': 'ii', 'task_create': 'ppii>p', 'task_end': 'p', 'snd_midi_play': 'pi>i', 'area_add': 'pp',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _glide(t, x, y, ylim, dx, dy, side, kind, snd):
    """a gliding piece's work (its 0x18-byte header before it, the box junk): the fields set; returns the work"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x44))
    o = 0x18
    struct.pack_into('<3f', b, o, x, y, t.rng.uniform(-3, 3))
    struct.pack_into('<2f', b, o + 0xC, dx, dy)
    struct.pack_into('<f', b, o + 0x18, ylim)
    b[o + 0x1C] = snd
    b[o + 0x1D] = kind
    b[o + 0x1F] = side
    return t.bytes(bytes(b)) + o


def boss2_glide_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(SND_MIDI_PLAY, 'pi>i', ret=t.rng.randint(0, 3))
    c.replace(AREA_ADD, 'pp')
    y = -80.0 if k % 5 == 0 else t.rng.uniform(-60, 20)
    ylim = y if k % 7 == 3 else y + (5.0 if (k // 3) % 2 else -5.0)   # equal heights too: the test is strict
    dx = t.rng.choice((-0.2, -0.05, -0.0499, 0.0, 0.0499, 0.05, 0.2, t.rng.uniform(-0.1, 0.1)))
    side, kind, snd = (0, 0, 1) if k % 7 == 3 else (k % 2, (k // 2) % 2, (k // 4) % 2)
    w = _glide(t, t.rng.uniform(-30, 30), y, ylim, dx, t.rng.uniform(-1, 0.5), side, kind, snd)
    return [w]


def boss2_glide_draw(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    w = _glide(t, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), 0.0, 0.0, 0.0, k % 2, 0, 0)
    return [w]


def boss2_glide_make(t):
    t.ret = 'r0'
    k = _next() - 1
    arm = t.buf(0x18 + 0x44) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<7f', spec, 0, *[t.rng.uniform(-30, 30) for _ in range(3)], 0, 0, 0, 0)
    struct.pack_into('<4f', spec, 0x18, t.rng.uniform(-3, 3), t.rng.uniform(-3, 3),
                     t.rng.uniform(-3, 3), t.rng.uniform(-30, 30))
    spec[0x39] = t.rng.getrandbits(8)
    spec[0x3A] = k % 2
    return [t.bytes(bytes(spec))]

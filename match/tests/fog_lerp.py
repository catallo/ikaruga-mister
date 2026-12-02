"""tests for match/src/fog_lerp.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

FOG = 0x8C1E7E2C                     # the fog's values in the stage's state: rgb, near, far, fade
TASK_CREATE = 0x8C079314
FOG_LERP_CREATE = 0x8C086A40

SIGS = {
    'fog_lerp': 'fpp', 'fog_range': 'ff', 'fog_color': 'iii', 'fog_fade_set': 'f', 'task_end': 'p',
    'fog_lerp_create': 'ppi',
}


def _work(t, body):
    return t.bytes(bytes(0x18) + bytes(body)) + 0x18


def _fog_state(t):
    for i in range(3):
        t.poke8(FOG + i, t.rng.randrange(256))
    t.pokef(FOG + 4, t.rng.uniform(-100, 100))
    t.pokef(FOG + 8, t.rng.uniform(-100, 100))
    t.pokef(FOG + 12, t.rng.uniform(-1, 1))


def fog_lerp(t):
    r = t.rng
    return [t.f(0.0, 1.0), t.floats(6, -50.0, 300.0), t.floats(6, -50.0, 300.0)]


def fog_lerp_update(t):
    t.shallow = True
    r = t.rng
    _fog_state(t)
    body = bytearray(0x38)
    for i in range(6):
        struct.pack_into('<f', body, 4 * i, r.uniform(-50.0, 300.0))
        struct.pack_into('<f', body, 0x18 + 4 * i, r.uniform(-50.0, 300.0))
    struct.pack_into('<f', body, 0x30, r.uniform(0.0, 1.2))
    struct.pack_into('<f', body, 0x34, r.uniform(0.05, 0.6))
    return [_work(t, body)]


def fog_lerp_create(t):
    r = t.rng
    c = _Calls(t)
    buf = t.buf(0x38)
    ret = buf if r.random() < 0.6 else 0
    c.replace(TASK_CREATE, 'ppii', ret, 1)
    frames = r.choice((-3, -1, 0, 1, 5, 40, 120))
    return [t.floats(6, -50.0, 300.0), t.floats(6, -50.0, 300.0), frames]


def fog_fade_to(t):
    _fog_state(t)
    c = _Calls(t)                       # fog_lerp_create's from (a stack array): its six words are noted
    c.replace(FOG_LERP_CREATE, '-pi', 0, 1, mem=((0, 6, 0, 4),))
    return [t.floats(6, -50.0, 300.0), t.rng.choice((-2, 0, 1, 30))]

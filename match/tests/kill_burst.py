"""tests for match/src/kill_burst.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
from model import _Calls

RAND_SEED = 0x8C174E90
SPARK_CREATE = 0x8C08C0BC

SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'spark_create': 'iipiff'}


def kill_burst(t):
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    calls = _Calls(t)
    calls.cell = t.words([t.buf(0x1000)])
    calls.replace(SPARK_CREATE, 'iipiff', 0, 3)
    t.ret = None
    pos = t.floats(3, -30.0, 30.0)
    vel = t.floats(3, -3.0, 3.0) if t.u32(0, 2) else 0
    flags = t.rng.choice((0x40, 0x41, 0x42, 0x40, 0, 1, 0x43, 0x62, t.u32(0, 0xFF)))
    return [t.f(0.3, 3.0), flags, pos, vel, t.rng.choice((0x3FFF, 0x3FFF, 0x1FFF, 0xFF, t.u32(0, 0xFFFF)))]

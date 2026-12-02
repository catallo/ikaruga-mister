"""tests for match/src/tween.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

TASK_UPDATE_INT = 0x8C07FE54
TASK_UPDATE_FLOAT = 0x8C07FF88


def _work(t, state, floats):
    """a tween's work (0x18 bytes) with its task header (0x18 before it), its variable and its lock"""
    if floats:
        var_bytes = struct.pack('<f', t.rng.uniform(-100.0, 100.0))
    else:
        var_bytes = struct.pack('<i', t.rng.randint(-100000, 100000))
    var = t.bytes(var_bytes)
    lock = t.bytes(bytes([t.rng.choice((0, 0, 1))])) if t.rng.random() < 0.8 else 0
    hdr = struct.pack('<BB2x5I', 0x80, 0, TASK_UPDATE_FLOAT if floats else TASK_UPDATE_INT, 0, 0, 0, 0)
    t.bytes(hdr)
    flags = t.rng.choice((0x80, 0x00, t.u32(0, 255)))
    if floats:
        frm = struct.pack('<f', t.rng.uniform(-100.0, 100.0))
        to = var_bytes if t.rng.random() < 0.25 else struct.pack('<f', t.rng.uniform(-100.0, 100.0))
    else:
        frm = struct.pack('<i', t.rng.randint(-100000, 100000))
        to = struct.pack('<i', t.rng.randint(-100000, 100000))
    step = t.rng.choice((0, t.rng.randint(-0x4000, 0x4000)))      # a step of 0: the phase stays at 0
    phase = -step if t.rng.random() < 0.2 else t.rng.randint(-0x4000, 0x4000)   # phase + step == 0 sometimes
    body = struct.pack('<BBhhh', flags, state, phase, step, t.rng.randint(-0x100, 0x100))
    body += frm + to + struct.pack('<II', lock, var)
    return t.bytes(body)


def tween_int_update(t):
    return [_work(t, t.rng.choice((0, 0, 1, 1, 2, 9)), False)]


def tween_float_update(t):
    return [_work(t, t.rng.choice((0, 0, 1, 1, 2, 9)), True)]


def tween_int_start(t):
    t.ret = 'r0'
    lock = t.bytes(bytes([t.rng.choice((0, 0, 1))])) if t.rng.random() < 0.8 else 0
    var = t.bytes(struct.pack('<i', t.rng.randint(-100000, 100000)))
    return [t.rng.getrandbits(32), lock, var, t.rng.randint(-100000, 100000), t.u32(1, 200)]


def tween_float_start(t):
    t.ret = 'r0'
    lock = t.bytes(bytes([t.rng.choice((0, 0, 1))])) if t.rng.random() < 0.8 else 0
    var = t.bytes(struct.pack('<f', t.rng.uniform(-100.0, 100.0)))
    return [t.f(-100.0, 100.0), t.rng.getrandbits(32), lock, var, t.u32(1, 200)]

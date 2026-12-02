"""tests for match/src/swarm.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls
from common import ARENA

STAGE_POS = 0x8C1E7D64             # stage_state_q +0x40
MAKE = 0x8C093ED4                  # FUN_8c093ed4: a part from a template

UNREACHED = {'swarm_rows_update': 'the second test of (step & 1) after the first failed (8C099676): the bit is 0 or 1, so the else-if is always true'}

SIGS = {'task_create': 'ppii>p', 'task_end': 'p'}


def _work(t, n, fields=()):
    """a task's work: its 0x18-byte header before it, then n bytes of junk with the fields (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _data(t, phase2=None):
    """a swinging part's extra data: centre, width, speed, angle, rate, second angle"""
    rate = t.rng.choice((0, 0x100, 0x1000, 0x2000, t.u32(0, 0x3000)))
    ph2 = t.rng.choice((0, 0x7000, 0x7FFF, 0x7FFF - rate, 0x8000 - rate, t.u32(0, 0xFFFF)))
    return t.bytes(struct.pack('<3f3i', t.rng.uniform(-30, 30), t.rng.uniform(0, 12), t.rng.uniform(-1.0, 0.3),
                               t.u32(0, 0xFFFF), rate, ph2))


def _part(t, data):
    """a part (0x7C bytes): a flag (set or clear), its place (y above or below 0), junk steps"""
    return t.bytes(struct.pack('<B3x3f', t.rng.choice((0, 1, 1)), t.rng.uniform(-30, 30),
                               t.rng.choice((-3.0, -0.2, 0.2, 5.0, t.rng.uniform(-5, 20))), t.rng.uniform(-1, 1)) +
                   bytes(t.rng.getrandbits(8) for _ in range(0x74 - 16)) + struct.pack('<II', 0, data))


def _src(t, kind='swing'):
    """a template (0x40 bytes of junk with the fields)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0x18, t.rng.uniform(-30, 30), t.rng.uniform(0, 12), t.rng.uniform(-1.0, 0.3))
    return t.bytes(bytes(b))


def _on_zero(t, part, data):
    """a third of the time the part's y plus the data's speed is exactly 0"""
    if t.u32(0, 2) == 0:
        vy = struct.unpack_from('<f', t.mem, data - ARENA + 8)[0]
        struct.pack_into('<f', t.mem, part - ARENA + 8, -vy)
    return part


def swarm_step(t):
    t.ret = 'r0'
    data = _data(t)
    return [_on_zero(t, _part(t, data), data)]


def swarm_step_b(t):
    t.ret = 'r0'
    data = _data(t)
    return [_on_zero(t, _part(t, data), data)]


def swarm_init(t):
    return [_part(t, _data(t)), _src(t)]


def swarm_init_b(t):
    return [_part(t, _data(t)), _src(t)]


def _make(t):
    """FUN_8c093ed4 gives a part (a third of the time none)"""
    t.ret = 'r0'
    part = _part(t, _data(t)) if t.u32(0, 2) else 0
    _Calls(t).replace(MAKE, 'pi', ret=part)
    return [_src(t)]


def swarm_make(t):
    return _make(t)


def swarm_make_b(t):
    return _make(t)


def swarm_make_drift(t):
    return _make(t)


def swarm_drift_step(t):
    t.ret = 'r0'
    data = t.bytes(struct.pack('<H2x', t.rng.choice((0, 59, 60, 61, 0xFFFF, t.u32(0, 200)))))
    return [_part(t, data)]


def swarm_init_drift(t):
    return [_part(t, t.bytes(b'\xAA\xBB\xCC\xDD')), _src(t)]


def swarm_spawn_update(t):
    t.ret = None
    _Calls(t).replace(MAKE, 'pi', ret=0)
    mem = ((0, 16, 0, 4),)
    state = t.rng.choice((0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2))
    timer = t.rng.choice((45, 45, 44, 0, t.u32(0, 100))) if state == 0 else t.rng.choice((0, 16, 32, 48, 64, 0, 16, 15, 17, t.u32(0, 100)))
    t.poke32(STAGE_POS, struct.unpack('<I', struct.pack('<f', t.rng.choice((100.0, 2149.0, 2150.0, 2151.0, 3000.0))))[0])
    return [_work(t, 0x48, [(0, '<BBHH', (state, t.u32(0, 1), timer, t.rng.choice((0, 1, 2, 3, 3, 0, 1, 2, 4, 7, 5, 9))))])]


def swarm_spawn_create(t):
    t.ret = 'r0'
    return []


def swarm_row_update(t):
    t.ret = None
    _Calls(t).replace(MAKE, 'pi', ret=0, mem=((0, 16, 0, 4),))
    y = t.rng.choice((-40.0, -39.9, -41.0, -45.0, 10.0, t.rng.uniform(-40, 45)))
    return [_work(t, 0x4C, [(0x40, '<2f', (y, t.rng.choice((-0.2, 0.2, 1.0, -3.0)))),
                            (0x48, '<H', (t.rng.choice((0, 0, 1, 48, 5)),)),
                            (0x4A, '<B', (t.rng.choice((0, 1, 2, 2, 3, 4)),))])]


def swarm_row_create(t):
    t.ret = None
    _Calls(t).replace(MAKE, 'pi', ret=0, mem=((0, 16, 0, 4),))
    return [t.f(-10.0, 50.0), t.f(-1.0, 1.0), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF)]


def swarm_rows_update(t):
    t.ret = None
    _Calls(t).replace(0x8C0994DC, 'ffii')
    state = t.rng.choice((0, 1, 1, 1, 1, 2))
    timer = t.rng.choice((30, 0, 5, 29)) if state == 0 else t.rng.choice((47, 47, 48, 49, 0, 20))
    t.poke32(STAGE_POS, struct.unpack('<I', struct.pack('<f', t.rng.choice((100.0, 6399.0, 6400.0, 6401.0, 7000.0))))[0])
    return [_work(t, 0x48, [(0, '<BBHH', (state, t.u32(0, 1), timer, t.u32(0, 6)))])]


def swarm_rows_create(t):
    t.ret = 'r0'
    return []

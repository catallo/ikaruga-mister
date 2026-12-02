"""tests for match/src/stage_events.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

STAGE_POS = 0x8C1E7D64
COUNTS = 0x8C1FFDE4
TASK_CREATE = 0x8C079314
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'watch_add': 'ii'}


def _rec(t, flags, kind, step, pos, fn):
    """a record: the step (the records to go on once it has run) at +2, the kind (what the probe returns) at +3: the
    halfword at +2's low and high bytes, as the game reads them. The callers keep the two different, so a C that reads
    one for the other differs"""
    b = bytearray(0x4C)
    struct.pack_into('<HBBi', b, 0, flags, step, kind, pos)
    struct.pack_into('<I', b, 8, fn)
    for i in range(0x34):
        b[0xC + i] = t.rng.getrandbits(8)
    return b


def _flags(t):
    """a record's flags: the bits the routine reads, with the position test, the end and the watch often set"""
    f = 0
    for bit in (1, 2, 4, 8, 0x80, 0x1000, 0x2000):
        if t.u32(0, 2) == 0:
            f |= bit
    if t.u32(0, 1):
        f |= 0x800
    if t.u32(0, 3) == 0:
        f |= 0x8000 if t.u32(0, 1) else 0
    f |= t.u32(0, 3) << 4 if t.u32(0, 1) else 0
    return f


def _stage(t):
    t.poke32(STAGE_POS, struct.unpack('<I', struct.pack('<f', t.rng.uniform(0.0, 400.0)))[0])


def _fn(t):
    """a routine for a record (or none): a recorder that returns a value, its result is watched"""
    if t.u32(0, 4) == 0:
        return 0
    return _Calls(t).recorder('p>i', ret=t.u32(1, 0x7F))


def stage_event_check(t):
    _stage(t)
    for s in range(4):
        t.poke8(COUNTS + s, t.u32(0, 3))
    flags = _flags(t) | (2 if t.u32(0, 1) else 0)
    rec = _rec(t, flags, t.u32(4, 9), t.u32(0, 3), t.u32(0, 400), _fn(t))      # kind 4-9, step 0-3
    rec_addr = t.bytes(bytes(rec))
    w = bytearray(0x10)
    struct.pack_into('<2iI', w, 4, t.u32(0, 400), t.u32(0, 400), rec_addr)
    t.ret = 'r0'                                           # the kind or the step it returns
    return [t.bytes(bytes(w)) + 0]


def stage_events_update(t):
    _stage(t)
    for s in range(4):
        t.poke8(COUNTS + s, t.u32(0, 1))
    table = bytearray()
    n = t.u32(1, 3)
    for i in range(n):
        last = i == n - 1
        flags = _flags(t) & ~0x8000
        if last:
            flags |= 0x8000
        table += _rec(t, flags, t.u32(2, 3), t.u32(0, 1), t.u32(0, 400), 0)       # kind 2-3, step 0-1
    table += bytes(0x4C * 2)                               # zeros after the table: no record is due there
    addr = t.bytes(bytes(table))
    w = bytearray(0x10)
    struct.pack_into('<2iI', w, 4, t.u32(0, 400), t.u32(0, 400), addr)
    return [t.bytes(bytes(w)) + 0]


def stage_events_create(t):
    if t.u32(0, 1):
        _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0)      # no memory: no task
    return [t.bytes(bytes(0x4C))]


stage_event_check.calls = 80        # the run that is due, has a routine and is watched (0x800) is one draw in many

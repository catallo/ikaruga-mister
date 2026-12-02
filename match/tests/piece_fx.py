"""tests for match/src/piece_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'track_start': 'pp', 'track_step': 'p>i', 'rand16': '>i',
    'FUN_8c08c228': 'p', 'FUN_8c08c2a0': 'p', 'FUN_8c08c318': 'p',
}


def _work(t, n, dying=0, fields=()):
    """a task's work (its 0x18-byte header before it, +1 the dying byte): n bytes, the fields (offset, format,
    values) packed in; returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _track_fields(t):
    """the track at the work's +0 (steps, value, index, hold): a table of 1 to 4 steps, which often ends at its
    last step with the track ready to end (hold 0 on the step that ends it)"""
    n = t.u32(1, 4)
    w = []
    for i in range(n):
        flags = t.rng.choice((0, 0, 0x40000000)) if i + 1 < n else 0
        w += [t.u32(0, 0xFFFF), flags | t.u32(0, 2)]
    ends = t.u32(0, 3) != 0
    if ends:
        w[2 * n - 1] |= 0x80000000
    index = n - 1 if ends and t.u32(0, 1) else t.u32(0, n - 1)
    hold = 0 if ends or t.u32(0, 2) == 0 else t.u32(0, 2)
    return (0, '<IiHH', (t.words(w), t.u32(0, 0xFFFF), index, hold))


def _pos(t):
    return t.bytes(struct.pack('<3f', t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)))


def piece_update(t):
    has_parent = t.u32(0, 3) != 0
    pw = _work(t, 0x44, dying=t.u32(0, 1)) if has_parent else 0
    w = _work(t, 0x44, fields=[
        _track_fields(t),
        (0x18, '<I', (pw,)),
        (0x1C, '<I', (_pos(t) if pw else 0,)),
        (0x3C, '<B', (t.rng.choice((0xFF, 0x41, 0x41, 0x40, 0x20, 0x80, 0x60)),)),
    ])
    return [w]


def piece_create(t):
    return [t.f(0.5, 2.0), t.rng.choice((0x00, 0x21, 0x40, 0x80, 0xC0, 0x3F, 0x7F)),
            0 if t.u32(0, 1) else _work(t, 0x44), _pos(t), t.floats(2, 0.1, 2.0), t.rng.getrandbits(16)]


def piece_spawn(t):
    return [t.rng.choice((0x00, 0x40, 0x80, 0x3F)), 0 if t.u32(0, 1) else _work(t, 0x44), _pos(t),
            t.f(0.5, 2.0), t.f(0.5, 2.0)]


def shot_hit_update(t):
    w = _work(t, 0x44, fields=[
        _track_fields(t),
        (0x2C, '<3f', (t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))),
        (0x3C, '<B', (t.rng.choice((0xFF, 0x41, 0x40, 0x20, 0x80, 0x60)),)),
    ])
    return [w]


def shot_hit_create(t):
    return [t.rng.choice((0x04, 0x07, 0x84, 0x00, 0x3F)), _pos(t), _pos(t), t.f(0.1, 1.0), t.f(1.0, 30.0)]

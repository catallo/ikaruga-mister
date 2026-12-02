"""tests for match/src/scatter.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

FLOW = 0x8C1E7D68                    # DAT_8c1e7d68: the float the pieces wait for

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'motion_step': 'iiipf>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslateEx': 'p', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'model_draw_motion': 'fiii>i',
}


def _work(t, fields):
    """a piece's work: its 0x18-byte header before it, then 0x28 bytes with the fields (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(0x28)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


_CALL = [0]


def scatter_update(t):
    t.shallow = True
    t.ret = None
    t.pokef(FLOW, t.rng.choice((0.0, 0.0, 1.0, -0.5)))
    # each call one of the 24 cases in turn: the state (3 is past the switch's cases and does nothing), x past
    # 115 or not, the count below, at or past the wait
    k = _CALL[0] = _CALL[0] + 1
    state, far, rel = k % 4, (k // 4) % 2, (k // 8) % 3
    x = (120.0, 125.0)[t.u32(0, 1)] if far else t.rng.choice((50.0, 115.0, -20.0))
    y = t.rng.choice((-130.0, -100.0, 10.0, -120.0))
    if state == 2:                                   # state 2 ends above -120 when done: the edge itself
        y = (-120.0, -120.0, -119.0, -121.0)[rel + far]
    wait = t.u32(1, 3)
    count = wait + (-1, 0, 1)[rel]
    fields = [
        (0x00, '<B', (state,)),
        (0x01, '<B', (t.u32(0, 1),)),
        (0x03, '<B', (t.u32(0, 1),)),
        (0x06, '<H', (wait,)),
        (0x08, '<H', (count,)),
        (0x0C, '<3f', (x, y, t.rng.uniform(-30, 30))),
        (0x1C, '<f', (t.rng.uniform(0, 4),)),
        (0x20, '<f', (t.rng.uniform(-0.1, 0.1),)),
        (0x24, '<f', (t.rng.uniform(-0.5, 0.5),)),
    ]
    return [_work(t, fields)]


def scatter_draw(t):
    t.shallow = True
    t.ret = None
    fields = [
        (0x02, '<B', (t.u32(0, 1),)),
        (0x05, '<B', (t.u32(0, 2),)),
        (0x0C, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))),
        (0x18, '<i', (t.u32(0, 0xFFFF),)),
        (0x1C, '<f', (t.rng.uniform(0, 5),)),
    ]
    return [_work(t, fields)]


def scatter_create(t):
    t.ret = 'r0'
    b = bytearray(0x3B)
    struct.pack_into('<3f', b, 0, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))
    b[0x38] = t.u32(0, 1)
    b[0x39] = t.u32(0, 255)
    b[0x3A] = t.u32(0, 1)
    return [t.bytes(bytes(b))]

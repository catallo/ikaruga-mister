"""tests for match/src/shot_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

SHIPS, PLAYER_DIR, STAGE = 0x8C1E7E88, 0x8C1E7E84, 0x8C1E7D24
SCORE_TOTAL, PLAY_MODE = 0x8C1E7D8C, 0x8C174E4C
CAM = 0x8C1E7E90
SIGS = {
    'njSetMatrix': 'ip', 'hit_list_add': 'ip', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njGetMatrix': 'p', 'obj_model_draw_motion': 'fiipi>i',
}


def _work(t, n, fields=()):
    """a task's work: its 0x18-byte header before it, then n bytes of junk with the fields (offset, format, values);
    returns the work's address"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def shot_side_reset(t):
    # side 0 or 1 (and a side above 0xFF, which the routine masks), the slot's flag negative or not
    side = t.rng.choice((0, 1, 0, 1, 0x101, t.u32(0, 3)))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x100))
    b[0x10 + (side & 0xFF)] = t.rng.choice((0xFF, 0x80, 0, 1, 0x7F, 0xFE))
    return [side, t.bytes(bytes(b))]


def shot_task_start(t):
    # the shot task's flags: play mode (3: the two scores decide; else each player's bit), the scores, the ships
    mode = t.rng.choice((3, 3, 0, 1, 2, 4, 0xFF, 0x0B, t.u32(0, 255)))
    t.poke8(PLAY_MODE, mode)
    s0, s1 = t.rng.choice(((0, 0), (1, 2), (2, 1), (5, 5), (t.u32(0, 9), t.u32(0, 9))))
    t.poke32(SCORE_TOTAL, s0)
    t.poke32(SCORE_TOTAL + 4, s1)
    for p in range(2):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
        t.poke32(SHIPS + 4 * p, t.bytes(bytes(b)))
    t.poke8(PLAYER_DIR, t.u32(0, 255))
    t.poke8(PLAYER_DIR + 1, t.u32(0, 255))
    t.poke8(PLAYER_DIR + 2, t.u32(0, 255))
    t.poke8(PLAYER_DIR + 3, t.u32(0, 255))
    return []


def hit_marker_update(t):
    # its owner's task (the work at +0) has ended (the header's byte +1) or not
    owner = _work(t, 0x40)
    t.poke8(owner - 0x17, t.rng.choice((0, 1, 0, 2)))
    return [_work(t, 0x14, [(0, '<I', (owner,))])]


def hit_marker_draw(t):
    # shallow: the matrix, the hit object's list and the matrix stack are noted, not run
    t.shallow = True
    t.ret = None
    mat = t.bytes(bytes(64))
    obj = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    v = t.rng.choice((0.0, 1.0, -1.0, 0.5, 2.0))
    fl = t.bytes(struct.pack('<f', v))
    ptr = t.bytes(struct.pack('<I', fl))
    # the value at +0x10 is the float's own in about half the calls (so "below" and "not above" both come up)
    x = v if t.rng.random() < 0.5 else t.rng.choice((0.0, 1.0, -1.0, 0.5, 2.0, 3.0))
    w = _work(t, 0x14, [(4, '<I', (mat,)), (8, '<I', (obj,)), (0xC, '<I', (ptr,)), (0x10, '<f', (x,))])
    return [w]


def hit_marker_make(t):
    # the owner and three values, and the float; the work is made when the task list has room
    return [t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFFFF),
            t.f(-10, 10)]


def shot_part_draw(t):
    # shallow: the matrix calls and the object's draw are noted (the draw's result is kept in the work's first byte)
    t.shallow = True
    t.ret = None
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    f = t.rng.uniform
    w = _work(t, 0xF0, [(4, '<2f', (f(-30, 30), f(-30, 30))), (0xC, '<f', (f(-30, 30),)),
                        (0x1C, '<i', (t.rng.randint(-0x8000, 0x8000),)),
                        (0x20, '<i', (t.rng.randint(-0x8000, 0x8000),)),
                        (0xA4, '<f', (t.rng.choice((0.0, 1.0, 5.5, -1.0, f(0, 40))),)),
                        (0xA8, '<I', (t.rng.choice((0x30003, 0x30004, t.u32(0, 0xFFFFFFFF))),))])
    return [w]



STAGE_BAR_SET, PIECE_BURST, CHAIN_ADD, BULLET_BURST_B = 0x8C08FF98, 0x8C0901B4, 0x8C082CA0, 0x8C08BE38
SND_SHOT_PLAY, TASK_END, AREA_ROTATE, AREA_ADD, MOTION_STEP = 0x8C07E1B0, 0x8C079474, 0x8C08B020, 0x8C08B0A4, 0x8C07CC64


def shot_part_update(t):
    # the burst path (model 0x30003, word +0x30 zero) or the step path (its answer 0 or 1, height above or below 40)
    c = _Calls(t)
    c.replace(STAGE_BAR_SET, 'p', tag=1)
    c.replace(PIECE_BURST, 'ppifff', tag=2)
    c.replace(CHAIN_ADD, 'iip', tag=3)
    c.replace(BULLET_BURST_B, 'ppiff', tag=4)
    c.replace(SND_SHOT_PLAY, 'pi', tag=5)
    c.replace(TASK_END, 'p', tag=6)
    c.replace(AREA_ROTATE, 'ppi', tag=7)
    c.replace(AREA_ADD, 'pp', tag=8)
    c.replace(MOTION_STEP, 'iiipf', tag=9)
    step = c.recorder('p', ret=t.rng.choice((0, 1)), tag=10)
    model = t.rng.choice((0x30003, 0x30003, 0x30003, 0x30004, 0x30005))
    hw = t.rng.choice((0, 0, 0, 1, 0x100))
    height = t.rng.choice((10.0, 39.9, 40.0, 40.1, -50.0, 0.0))
    f = t.rng.uniform
    w = _work(t, 0xF4, [(0xA8, '<I', (model,)), (0x30, '<H', (hw,)), (0x2A, '<B', (t.rng.getrandbits(8),)),
                        (0x2B, '<B', (t.rng.getrandbits(8),)), (0xC, '<f', (f(-30, 30),)),
                        (8, '<f', (height,)), (0x10, '<3f', (f(-3, 3), f(-3, 3), f(-3, 3))),
                        (0x20, '<i', (t.rng.randint(-0x8000, 0x8000),)), (0x4, '<2f', (f(-30, 30), f(-40, 40))),
                        (0xA4, '<f', (t.rng.choice((0.0, 1.0, 5.5, f(0, 40))),)),
                        (0xAC, '<I', (step,))])
    return [w]

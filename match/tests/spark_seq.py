"""tests for match/src/spark_seq.c (tools/difftest.py; match/GUIDE.md says how they are written). The callees that
draw, hit or make parts are recorders that note what they were given and answer what the test chooses (watch_count,
the object's model result, the flash); spark_side_make is a recorder too (its arguments are noted: the kind, the flag
and the height in fr4); task_create answers a made work or 0; task_end, rand_f and the arithmetic run as the game's code."""
import struct

from common import ARENA
from model import _Calls as _Base

CAM, G_FRAME_RUN = 0x8C1E7E90, 0x8C174E04
RAND_SEED = 0x8C174E90          # rand16's state (rand_f's too): poked, so each call's random sizes differ
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'p', 'njTranslate': 'ifff',
        'sprite_draw_3d': 'iib8i>i'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is, so each case comes up whatever the random numbers"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _a(name):
    from main import _addr
    return _addr(name)


def _work(t, n):
    """a task's work of n bytes of junk (the caller adds its 0x18-byte header)"""
    return bytearray(t.rng.getrandbits(8) for _ in range(n))


def _made(t):
    """a part_b_make's answer: 0 or a made work (its header and 0x7C bytes of junk) with a 2-byte room"""
    if not t.u32(0, 1):
        return 0
    room = t.buf(2)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<I', b, 0x18 + 0x78, room)
    return t.bytes(bytes(b)) + 0x18


def _cam(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def spark_seq_update(t):
    """a sequence: its frame and limit (past the limit ends it), its state (0 to 3), its timer (over 15 bursts), its
    flags (the side, the second row's flip, the rise of 7.5) and kind (0 or 1), its height; watch slot 1 empty or not"""
    n = _next()
    c = _Base(t)
    c.replace(_a('watch_count'), 'i', ret=1 if n % 4 == 0 else 0, tag=1)
    c.replace(_a('part_b_make'), '-i', ret=_made(t), tag=2, mem=[(0, 6, 0, 4), (0, 1, 0x38, 0, 'b')])
    b = _work(t, 0x10)
    f = t.rng.uniform
    struct.pack_into('<HHHBBBxxxf', b, 0, 0 if n % 5 != 4 else 5, 9 if n % 5 != 4 else 3,
                     (0, 15, 16, 20, 2, 9, 30)[n % 7], (1, 1, 0, 2, 3, 1)[n % 6],
                     (0x00, 0x80, 0x40, 0xC1, 0x41, 0x81)[n % 6], n % 2, f(-40, 40))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def spark_seq_make(t):
    """makes a sequence: task_create answers a made work (its room of 0x10 after the header) or 0"""
    made = 0
    if t.u32(0, 1):
        made = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x10))) + 0x18
    c = _Base(t)
    c.replace(_a('task_create'), 'ppii', ret=made, tag=1)
    return [t.f(-40, 40), t.u32(0, 0xFFFF), t.u32(0, 255), t.u32(0, 255)]


def spark_flash_draw(t):
    """the flash: the frame's parity picks the sprite's colour, the flash's bit the other colour; the sprites are
    noted (shallow): their flags, ids, scales (8 bytes) and angles"""
    t.shallow = True
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    t.poke32(G_FRAME_RUN, _next())
    return [t.u32(0, 255)]


def spark_obj_draw(t):
    """a spark object: its place and turns, its model's result (0 shows the flash and the hit object), its length
    (over 0 draws the beam of four sprites at its arms, the scale its length), its kind (the colour bit)"""
    _cam(t)
    n = _next()
    c = _Base(t)
    c.replace(_a('njPushMatrixEx'), '', tag=1)
    c.replace(_a('njPopMatrixEx'), '', tag=2)
    c.replace(_a('njTranslate'), 'ifff', tag=3)
    c.replace(_a('njRotateX'), 'ii', tag=4)
    c.replace(_a('njRotateY'), 'ii', tag=5)
    c.replace(_a('njRotateZ'), 'ii', tag=6)
    c.replace(_a('obj_model_draw_nodes_motion'), 'fiipppi', ret=(0, 0, 1, 2)[n % 4], tag=7)
    c.replace(_a('spark_flash_draw'), 'i', tag=8)
    c.replace(_a('hit_list_add'), 'ip', tag=9)
    c.replace(_a('sprite_draw_here_nearer'), 'fii-i', tag=10, mem=[(2, 2, 0, 4)])
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x184))
    struct.pack_into('<3f', b, 4, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<3i', b, 0x20, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000), 0)
    b[0x2A] = (0, 1, 2, 3)[n % 4]
    struct.pack_into('<f', b, 0x84, f(0, 6))
    struct.pack_into('<3f', b, 0x88, f(-30, 30), f(-30, 30), f(-3, 3))
    struct.pack_into('<3f', b, 0x94, f(-30, 30), f(-30, 30), f(-3, 3))
    struct.pack_into('<f', b, 0x170, (0.0, 2.5, -1.0, 0.0, 0.05)[n % 5])
    struct.pack_into('<i', b, 0x174, t.rng.randint(0, 0xFFFF))
    b[0] = 0
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def spark_seq_event_make(t):
    """a stage event's routine: spark_seq_make at height 37.5, limit 300, flags 65, kind 0 (runs deep: its task_create
    is a recorder answering a made work of 0x10 after its header, or 0). The record's argument is not used."""
    made = 0
    if t.u32(0, 1):
        made = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x10))) + 0x18
    c = _Base(t)
    c.replace(_a('task_create'), 'ppii', ret=made, tag=2)
    t.ret = None
    return [t.u32(0, 0xFFFFFFFF)]

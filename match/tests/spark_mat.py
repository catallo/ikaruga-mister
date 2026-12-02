"""tests for match/src/spark_mat.c (tools/difftest.py; match/GUIDE.md says how they are written). A spark's work (0x20 bytes,
its header before it) is built with its alpha, frame, matrix, flags, sprite, angle, depth and scale; the ships are Player
blobs (0x134 bytes, the mode at +0x9E) in the ships table. task_create and task_end are recorders (_Calls); rand16 and
rand_f run as the game's. The draw is shallow: its matrix calls and sprite_draw_3d are noted with their arguments."""
import struct

from model import _Calls

SHIPS = 0x8C1E7E88                       # the two ships' Player pointers (ships_q)
TASK_CREATE, TASK_END = 0x8C079314, 0x8C079474
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'ip', 'njRotateY': 'ii', 'njRotateX': 'ii',
        'njTranslate': 'ifff', 'sprite_draw_3d': 'iib8i'}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _ship(t, mode):
    """a ship's Player (0x134 bytes) with its mode at +0x9E; the header before it"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    b[0x9E] = mode
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _spark(t, alpha, frame, flags=None):
    """a spark's work (0x20 bytes) with its header before it: alpha, frame, the matrix (a 16-float buffer), the flags,
    sprite, angle, depth and scale set; returns the work's address"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x20))
    b[0] = alpha
    struct.pack_into('<H', b, 2, frame)
    struct.pack_into('<I', b, 4, t.buf(0x40))
    struct.pack_into('<I', b, 8, flags if flags is not None else t.rng.choice((0x21840000, 0x21870000)))
    struct.pack_into('<I', b, 0xC, t.rng.randrange(0x11000, 0x11010))
    struct.pack_into('<i', b, 0x10, t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<f', b, 0x14, f(0, 3))
    struct.pack_into('<2f', b, 0x18, f(-0.2, 0.2), f(-0.1, 0.1))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


# -- spark_mat_make ---------------------------------------------------------------------------------------------
def spark_mat_make(t):
    """the spark made for side 0 or 1 whose ship's mode has bit 0x10 or not; the task (recorded) gives its work, or 0 for
    one call in five (nothing is made)"""
    n = _next('spark_mat_make')
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t, 0x10 if (n // (p + 1)) % 2 else t.rng.getrandbits(8) & 0xEF))
    c = _Calls(t)
    buf = t.buf(0x20)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    matrix = t.buf(0x40)
    return [n % 2, matrix]


# -- spark_mat_update -------------------------------------------------------------------------------------------
def spark_mat_update(t):
    """the spark's alpha under 0x34 (it ends: task_end, recorded) or not; its frame odd or even (its sprite picked again)"""
    n = _next('spark_mat_update')
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=2)
    alpha = (0x33, 0x34, 0x40, 0xFF, 0x00, 0x66, 0x20)[n % 7]
    frame = t.rng.randrange(0x10000) if n % 3 else (n % 2)
    return [_spark(t, alpha, frame & 0xFFFF)]


# -- spark_mat_draw ---------------------------------------------------------------------------------------------
def spark_mat_draw(t):
    """the draw: shallow (its matrix calls and the sprite are noted); the alpha in draw_color_a's top byte"""
    t.shallow = True
    t.ret = None
    n = _next('spark_mat_draw')
    alpha = t.rng.randrange(256) if n % 2 else 0xFF
    return [_spark(t, alpha, t.rng.randrange(0x10000))]

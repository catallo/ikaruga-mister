"""tests for match/src/ring11_burst.c (tools/difftest.py; match/GUIDE.md says how they are written). ring11_make's shots
(ring_shot_make) are recorders noting the centre and the angle; burst_timer_make runs deep (its task made). The timer's
update: its piece (FUN_8c0c4d6c) is a recorder noting the record, task_end a recorder. The piece's draw is shallow, the
model and the hit list noted. piece_end_burst's bullets, spray and chain are recorders; its stack argument is its n."""
import struct

from common import ARENA
from model import _Calls

SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'ii', 'njRotateY': 'ii',
    'njRotateZ': 'ii', 'obj_model_draw_motion': 'fiipi>i', 'hit_list_add': 'ip',
}
CAMERA = 0x8C1E7E90                  # DAT_8c1e7e90: the stage camera's work (its distance, an int, at +8)
STAGE_POS = 0x8C1E7D64               # stage_state_q.pos (the float at +0x40 of the stage state)
PIECE_MAKE = 0x8C0C4D6C              # FUN_8c0c4d6c: a burst's piece (not yet named)
_K = [0]


def _a(name):
    from main import _addr
    return _addr(name)


def _next():
    _K[0] += 1
    return (_K[0] - 1) % 25


def _camera(t):
    cam = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    struct.pack_into('<i', t.mem, cam - ARENA + 8, t.rng.randint(100, 2000))
    t.poke32(CAMERA, cam)


# -- ring11_make ----------------------------------------------------------------------------------------------------
def ring11_make(t):
    """a ring of eleven shots about the owner's point (x at +4, y at +8, random; the record at +0xC4 random), each
    shot's centre and angle noted by ring_shot_make's recorder; the timer made deep"""
    t.ret = None
    c = _Calls(t)
    c.replace(_a('ring_shot_make'), '-i', ret=0, tag=1, mem=((0, 3, 0, 4),))      # the centre (on the stack): its contents
    owner = bytearray(t.rng.getrandbits(8) for _ in range(0x100))
    struct.pack_into('<ff', owner, 4, t.rng.uniform(-40, 40), t.rng.uniform(-60, 60))
    return [t.bytes(bytes(owner))]


# -- burst_timer_update ---------------------------------------------------------------------------------------------
def burst_timer_update(t):
    """a burst timer (0x44 bytes, its header before it): its frame count going on, and at 60 its piece made from its
    record (noted) and the timer ended; the stage's position short of 13500 or past it (then the timer ends at once)"""
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(PIECE_MAKE, 'b64', ret=0, tag=1)
    c.replace(_a('task_end'), 'p', tag=2)
    hdr = bytes(0x18)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x44))
    struct.pack_into('<h', b, 0, (59, 3, 60, -1, 30)[k % 5])
    work = t.bytes(hdr + bytes(b)) + 0x18
    t.poke32(STAGE_POS, struct.unpack('<I', struct.pack('<f', 13500.0 if k % 3 else 13600.0))[0])
    return [work]


# -- burst_timer_make -----------------------------------------------------------------------------------------------
def burst_timer_make(t):
    """a burst timer made (task_create deep: the last five runs have no memory) with its record copied from the given
    0x40 bytes and the record's team byte flipped"""
    t.ret = None
    src = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    return [src]


# -- burst_piece_draw -----------------------------------------------------------------------------------------------
def burst_piece_draw(t):
    """a burst piece's draw (shallow): its model in place less the camera's distance, its angles, its visible byte (0 or
    not by the run), its hit list entry when hidden and its motion running (+0x6A nonzero or not)"""
    t.shallow = True
    _camera(t)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x78))
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-50, 50))
    struct.pack_into('<ii', b, 0x20, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<f', b, 0x70, t.rng.uniform(0.0, 2.0))
    b[0x6A] = t.rng.choice((0, 3, 0, 7))
    b[0x6D] = t.rng.randrange(256)
    return [_work(t, b)]


def _work(t, b):
    """a work (its header before it) from bytes b"""
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


# -- piece_end_burst ------------------------------------------------------------------------------------------------
def piece_end_burst(t):
    """a piece's burst at a point with its velocity: the bullets (bullet_burst_b), the spray (piece_burst) and the chain
    (chain_add), each noted by its recorder; the object's colour and side bits random; the count on the stack"""
    t.ret = None
    c = _Calls(t)
    c.replace(_a('bullet_burst_b'), 'b12b12iff', tag=1)
    c.replace(_a('piece_burst'), 'fpb12iff', tag=2)
    c.replace(_a('chain_add'), 'ccb12', tag=3)
    obj = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    pos = bytearray(12)
    struct.pack_into('<3f', pos, 0, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    vel = bytearray(12)
    struct.pack_into('<3f', vel, 0, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    return [t.u32(0, 0xFFFF), t.bytes(bytes(obj)), t.bytes(bytes(pos)), t.bytes(bytes(vel)), t.u32(0, 5),
            t.f(-3.0, 3.0)]

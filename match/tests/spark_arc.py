"""tests for match/src/spark_arc.c (tools/difftest.py; match/GUIDE.md says how they are written). A spark's work (0x60
bytes, its task header before it): its state, side, counter, timer, arc angle, index, places and aim. wisp_aim_a is a
recorder (its speed, kind, place and angle noted); the sines, aim_turn_to, rand16 and rand_f run as the game's. The
spark's piece (spark_piece_make) is shallow: piece_create is noted."""
import struct

from common import ARENA
from model import _Calls

WISP_AIM_A = 0x8C091748
SHIPS_Q, MODE = 0x8C1E7E88, 0x8C174E4C      # the two ships (their places at +0x60) and the players' mode: aim_turn_to
SIGS = {'piece_create': 'fcppb8i', 'rand16': '>i', 'wisp_aim_a': 'fipi'}


def _ships(t):
    """the two ships aim_turn_to aims at (ships_q, places at +0x60 and +0x64), the mode from 0 to 3"""
    for k in range(2):
        b = bytearray(0x140)
        struct.pack_into('<2f', b, 0x60, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))
        t.poke32(SHIPS_Q + 4 * k, t.bytes(bytes(b)))
    t.poke8(MODE, t.rng.choice((0, 1, 2, 3)))


def _spark(t, state, side, counter, timer, angle, index):
    """a spark's work (the task header before it), the places and the aim random; returns the work's address"""
    hdr = bytes(0x18)
    r = t.rng
    _ships(t)
    w = bytearray(r.getrandbits(8) for _ in range(0x60))
    w[4] = state
    w[5] = side
    w[7] = counter
    struct.pack_into('<H', w, 8, timer)
    struct.pack_into('<i', w, 0xC, angle)
    w[0x15] = index
    struct.pack_into('<3f', w, 0x1C, r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-2, 2))
    struct.pack_into('<i', w, 0x2C, r.randrange(-0x4000, 0x14000))
    struct.pack_into('<3f', w, 0x34, r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-2, 2))
    struct.pack_into('<3f', w, 0x40, r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-2, 2))
    struct.pack_into('<3f', w, 0x4C, r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-2, 2))
    return t.bytes(hdr + bytes(w)) + 0x18


def _step_case(t, k):
    """the spark's state for the call k (0 to 24): make, the arc (its angle short of, or at and past the half turn),
    the fire times (before, at and after the time), the counter's spread bits, and the sides"""
    state = (0, 1, 1, 2, 2, 2, 3)[k % 7]
    side = k & 1
    counter = t.rng.randrange(4)
    timer = t.rng.choice((0, 5, 30, 100, 0x7F, 0x80, 0x90, 0x10))
    if state == 2:                                  # past the fire times, most often
        timer = t.rng.choice((0, 3, 0x7F, 0x80, 0x90, 0x100, 0x180, 0x200, 0x10, 0x30))
    angle = (0, 0x3F00, 0x3FFF, 0x4000, 0x7F00, 0x200)[k % 6] if state == 1 else 0
    index = t.rng.randrange(5)
    return _spark(t, state, side, counter, timer, angle, index)


def spark_fan_step(t):
    """one step of the fan spark: states 0 to 3, both sides, the spreads, five wisps at a fire"""
    t.ret = 'r0'
    _Calls(t).replace(WISP_AIM_A, 'fipi', tag=1)
    return [_step_case(t, _next())]


def spark_aim_step(t):
    """one step of the aim spark (its wisp at a fire, the spread from the timer's bits 0x10 and 0x7F)"""
    t.ret = 'r0'
    _Calls(t).replace(WISP_AIM_A, 'fipi', tag=1)
    return [_step_case(t, _next())]


def spark_piece_make(t):
    """the spark's piece: its parent and place (+0x180) with the flag byte (only its low 8 bits matter: 0x100 reads
    as 0, so 7 is made)"""
    t.shallow = True
    t.ret = None
    work = t.buf(0x200)
    return [work, t.rng.choice((0, 1, 2, 0x100, 0xFF, 0x1FF))]


_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25

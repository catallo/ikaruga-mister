"""tests for match/src/side_ctl.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
is 0x290 bytes (its task header before it). The make, the place and the fire run deep: the Ninja matrix routines and
the bullets run for real; the sound (snd_midi_play) is recorded."""
import struct

from model import _Calls
from main import _addr

PLAY_MODE, SCORE, SHIPS, DIR_Q, STAGE, RAND_SEED = 0x8C174E4C, 0x8C1E7D8C, 0x8C1E7E88, 0x8C1E7E84, 0x8C1E7D24, 0x8C174E90
SND_MIDI_PLAY = 0x8C07DD44


def _bits(v):
    return struct.unpack('<I', struct.pack('<f', v))[0]


def _ship(t):
    """a ship's work, 0x100 bytes, its flags random"""
    b = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x100)))
    return b


def side_ctl_make(t):
    """the make: each play mode (one player, both, the scores decide), the sides, the ships' flags, the angles"""
    t.ret = None
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    t.poke8(PLAY_MODE, t.rng.choice((1, 2, 3, 3, 0, 1)))
    lo, hi = (7, 500) if t.rng.random() < 0.5 else (500, 7)
    t.poke32(SCORE, t.rng.choice((lo, hi, 0xFFFFFFFF)))
    t.poke32(SCORE + 4, t.rng.choice((hi, lo, 0)))
    t.poke32(SHIPS, _ship(t))
    t.poke32(SHIPS + 4, _ship(t))
    for k in range(4):
        t.poke8(DIR_Q + k, t.rng.getrandbits(8))
    return []


def side_ctl_place(t):
    """the place: the stage's view turns the side's place (x, 0, -y) into its point"""
    t.ret = None
    c = _Calls(t)
    c.replace(_addr('njPushMatrixEx'), '', tag=1)
    c.replace(_addr('njPopMatrixEx'), '', tag=2)
    c.replace(_addr('njTranslateEx'), 'p', tag=3, mem=((0, 3, 0, 4),))
    c.replace(_addr('njRotateX'), 'ii', tag=4)
    c.replace(_addr('njRotateY'), 'ii', tag=5)
    c.replace(_addr('njRotateZ'), 'ii', tag=6)
    c.replace(_addr('njCalcPointEx'), '-p', tag=7, mem=((0, 3, 0, 4),),
              put=((1, [_bits(t.rng.uniform(-30, 30)) for _ in range(3)]),))
    w = bytearray(0x290)
    for k in range(2):
        for j in range(3):
            struct.pack_into('<f', w, 8 + 12 * k + 4 * j, t.rng.uniform(-40, 40))
    base = t.bytes(bytes(0x18) + bytes(w)) + 0x18
    t.poke32(STAGE + 0x144, t.rng.randrange(-0x8000, 0x8000) & 0xFFFFFFFF)
    t.poke32(STAGE + 0x148, t.rng.randrange(0, 0x10000))
    t.poke32(STAGE + 0x14C, t.rng.randrange(0, 0x10000))
    t.poke32(STAGE + 0x150, t.rng.randrange(0, 0x10000))
    for j in range(3):
        t.pokef(STAGE + 0x154 + 4 * j, t.rng.uniform(-30, 30))
    return [base, t.u32(0, 1)]


def side_ctl_fire(t):
    """the fire: a side off, on and not yet due, due (fires), one frame past (sets its flag)"""
    t.ret = None
    _Calls(t).replace(SND_MIDI_PLAY, 'pi', 0, 4)
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    w = bytearray(0x290)
    w[0] = t.rng.choice((0, 0, 1))
    w[1] = t.rng.choice((0xFF, 0, 1, 0, 1))
    w[2] = t.rng.choice((0xFF, 0, 1, 0, 1))
    w[0x154] = 0
    w[0x155] = 0
    struct.pack_into('<h', w, 6, t.rng.choice((0, 1, 2, 0x1E, 0x1F, 0x20)))
    for k in range(2):
        for j in range(3):
            struct.pack_into('<f', w, 8 + 12 * k + 4 * j, t.rng.uniform(-40, 40))
    struct.pack_into('<4i', w, 0x168, 0, 0, 0, 0)
    base = t.bytes(bytes(0x18) + bytes(w)) + 0x18
    return [base, t.u32(0, 1)]

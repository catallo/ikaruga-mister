"""tests for match/src/entry.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct

from common import ARENA
from model import _Calls
from rank import _stamp, RANK_POS, SCORES_A, TABLE, STAGE_UNK18, G_MODE_PREV

PADS, REP = 0x8C174D70, 0x8C1E7D0C
SND_MIDI, SND_SHOT, PAD_REPEAT = 0x8C07DD44, 0x8C07E1B0, 0x8C07FE10

SIGS = {}


def _calls(t, *specs):
    """callees replaced by recorders: (addr, sig, returned value[, mem])"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x6000)])
    for tag, spec in enumerate(specs, 2):
        addr, sig, ret = spec[:3]
        mem = spec[3] if len(spec) > 3 else ()
        c.replace(addr, sig, ret, tag, mem)
    return c


def _rank_state(t):
    r = t.rng
    t.poke8(STAGE_UNK18, r.choice((0, 1)))
    t.poke8(G_MODE_PREV, r.choice((12, 7)))
    for k in range(6):
        t.poke8(RANK_POS + k, r.choice((0xFF, 0, 5, 19, r.randrange(20))))
    for i in range(0x30 * 3):
        t.poke8(SCORES_A + i, r.randrange(256))
    for s in range(3):
        for b in range(12):
            for j in range(16):
                t.poke8(TABLE + s * 0xF00 + b * 0x140 + 19 * 16 + j, r.randrange(256))


def _work(t, pl, cursor, letter, blink, name):
    w = bytearray(t.rng.randrange(256) for _ in range(0x18))
    w[2] = pl
    w[8] = letter
    w[9] = blink
    w[10] = cursor
    w[11:14] = name
    w[14] = 0
    return t.bytes(bytes(w))


def name_back(t):
    r = t.rng
    cursor = r.choice((0, 0, 1, 2, 3, 4))
    _calls(t, (SND_SHOT, 'pi', 0))
    return [_work(t, r.randrange(2), cursor, r.randrange(0x41, 0x6F), r.randrange(2),
                  bytes(r.choice(b'ABCXYZ 19!') for _ in range(3)))]


def name_next(t):
    r = t.rng
    cursor = r.choice((0, 1, 2, 3, 3, 2))
    _rank_state(t)
    _stamp(t)
    _calls(t, (SND_MIDI, 'pi', 0))
    return [_work(t, r.randrange(2), cursor, r.randrange(0x41, 0x6F), r.randrange(2),
                  bytes(r.choice(b'ABCXYZ 19!') for _ in range(3)))]


def name_finish(t):
    r = t.rng
    cursor = r.choice((0, 1, 2, 3))
    _rank_state(t)
    _stamp(t)
    _calls(t, (SND_MIDI, 'pi', 0))
    return [_work(t, r.randrange(2), cursor, r.randrange(0x41, 0x6F), r.randrange(2),
                  bytes(r.choice(b'ABCXYZ 19!') for _ in range(3)))]

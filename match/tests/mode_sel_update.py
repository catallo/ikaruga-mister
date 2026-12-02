"""tests for match/src/mode_sel_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The mode select's work
(0x24 bytes, its header before it) is built per call from CASES (a state and what its fields are set to: the count, frames,
timer, cursor, alphas, layout), the rest junk; the two pads are Pad blobs (0x34 bytes, pressed at +0x10) where pad1_q points.
The pick and the cursor's move (mode_sel_pick, mode_sel_cursor) run as the game's own; the sounds, the fade and the stage's join
are recorders (_Calls) noting their arguments."""
import random
import struct

from common import ARENA
from model import _Calls

PADS = 0x8C174D70                   # pad1_q: two Pad pointers
PLAY_MODE, BACKUP_13, FADE_BUSY = 0x8C174E4C, 0x8C1E4057, 0x8C17540C
SND_MIDI_PLAY, FADE_START, STAGE_JOIN_BOTH = 0x8C07DD44, 0x8C07A788, 0x8C08348C
SIGS = {}

PRESS = (0x00, 0x10, 0x20, 0x01, 0x02, 0x04, 0x08, 0x0F, 0x30, 0x40, 0x11, 0x21)


def _cases():
    r = random.Random(7)
    c = []
    # 0: the alphas rise; the end at count 45 (as a short: above 45) sets the numbers, then the layout by the backup's byte
    for cnt in (0, 1, 22, 44, 45, 46, 0x7FFF, 0x8000, 0xFFFF, 0xFFD3):
        for bk in (3, 0, 1):
            c.append((0, dict(count=cnt, backup=bk)))
    # 1 and 6: the slide, the end at count 1 (the sound of the cursor's option, or 0x104/0x105)
    for st in (1, 6):
        for cnt in (0, 1, 2, 30, 0xFFFF):
            for cu in (0, 1, 2):
                c.append((st, dict(count=cnt, cursor=cu)))
    # 2 and 7: the arrows rise; end at count 30 (above 30); then the choose code with its frames and pads
    for st in (2, 7):
        for cnt in (0, 1, 15, 29, 30, 31, 0xFFFF, 0x8001):
            c.append((st, dict(count=cnt, frames=r.choice((2, 50)), mode=r.choice((0, 1, 2, 3)))))
    # 3 and 8: the choose code
    for st in (3, 8):
        for fr in (1, 2, 0x293):
            for cu in (0, 1, 2, -1):
                for tm in (0, 7):
                    for mode in (0, 1, 2, 3):
                        for p in range(2):
                            c.append((st, dict(frames=fr, cursor=cu, timer=tm, mode=mode,
                                               pr=(r.choice(PRESS), r.choice(PRESS)))))
    for st in (3, 8):
        for cu in (0, 1, 2):
            for mode in (1, 2, 3):
                for p0 in PRESS:
                    for p1 in (0x00, 0x10, 0x20, 0x01):
                        c.append((st, dict(frames=9, cursor=cu, timer=0 if (p0 + p1) % 3 else 5, mode=mode, pr=(p0, p1))))
    # 4 and 5: the blink
    for bl in (0, 1, 2, 3, 4, 5, 6, 30, 31, 0xFFFF):
        c.append((5, dict(blink=bl)))
    for st in (4, 4, 5):
        c.append((st, dict(blink=r.randint(0, 0xFFFF))))
    # 9: the leaving
    for cnt in (0, 1, 2, 3, 4, 0xFFFE):
        for fb in (0, 1, 0xFF):
            for cu in (0, 1, 2, 0x100):
                c.append((9, dict(count=cnt, fade_busy=fb, cursor=cu)))
    # past 9, and each state's tail with the alphas at the edges
    for st in (10, 11, 0x7FFF, 0xFFFF):
        c.append((st, dict()))
    edges = (0, 1, 0x3E, 0x3F, 0x40, 0x4F, 0x50, 0x5E, 0x5F, 0x60, 0x66, 0x67, 0x68, 0x80, 0xEE, 0xEF, 0xF0, 0xFE, 0xFF)
    for st in (2, 3, 4, 5, 7, 8, 9, 10):
        for three in (0, 1, 2):
            for cu in (0, 1, 2, 3):
                lit = tuple(r.choice(edges) for _ in range(3))
                mark = tuple(r.choice(edges) for _ in range(3))
                c.append((st, dict(three=three, cursor=cu, lit=lit, mark=mark, frames=0x293, timer=3, mode=0,
                                   count=3, blink=5)))
    for lv in (0xEE, 0xEF, 0xF0):
        for cu in (0, 1, 2):
            c.append((3, dict(three=1, cursor=cu, lit=(lv, lv, lv), mark=(0xFF, 0x67, 0x68), frames=0x293, timer=3, mode=0)))
    for st in (0, 1, 6):
        c.append((st, dict(lit=(1, 2, 3), mark=(0, 0, 0), count=5, cursor=1, three=1)))
    return c


CASES = _cases()
UNREACHED = {'mode_sel_update': 'the compare of the state with 0 (8C0D0EA6: the state is an unsigned halfword, already compared above 9) never '
                                'fails; and after a forward press of the two-option layout the cursor is 1 (it was 0, or already not 0), '
                                'so the sound 0x104 of a cursor at 0 (8C0D1334 for the first player, 8C0D1428 for the second) never plays'}


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def mode_sel_update(t):
    t.ret = None
    i = _index(t, 'mode_sel_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke8(PLAY_MODE, o.get('mode', rng.choice((0, 1, 2, 3))))
    t.poke8(BACKUP_13, o.get('backup', rng.choice((3, 0, 1))))
    t.poke8(FADE_BUSY, o.get('fade_busy', rng.randint(0, 1)))
    for k, p in enumerate(o.get('pr', (rng.choice(PRESS), rng.choice(PRESS)))):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, p)
        t.poke32(PADS + 4 * k, a)
    c1 = _Calls(t)
    c1.replace(SND_MIDI_PLAY, 'ph', ret=rng.randint(0, 2), tag=1)
    c1.replace(FADE_START, 'iiiii', tag=2)
    c1.replace(STAGE_JOIN_BOTH, '', tag=3)
    b = bytearray(rng.getrandbits(8) for _ in range(0x24))
    struct.pack_into('<3f', b, 0, rng.uniform(-900, 900), rng.uniform(-60, 60), rng.uniform(0, 3))
    struct.pack_into('<I', b, 0x0C, o.get('frames', rng.choice((1, 2, 0x293, 0x4EB))))
    struct.pack_into('<H', b, 0x10, state)
    struct.pack_into('<H', b, 0x12, o.get('count', rng.choice((0, 1, 5, 29, 30, 44, 45))))
    struct.pack_into('<H', b, 0x14, o.get('timer', rng.choice((0, 0, 1, 30))))
    struct.pack_into('<h', b, 0x16, o.get('cursor', rng.choice((0, 1, 2))))
    struct.pack_into('<3B', b, 0x19, *o.get('lit', (rng.choice((0x3F, 0x80, 0xFF)),) * 3))
    struct.pack_into('<3B', b, 0x1D, *o.get('mark', (rng.choice((0, 0x5F, 0xFF)),) * 3))
    struct.pack_into('<H', b, 0x20, o.get('blink', rng.choice((1, 2, 3, 30))))
    struct.pack_into('<B', b, 0x22, o.get('three', rng.randint(0, 1)))
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]


mode_sel_update.calls = len(CASES)

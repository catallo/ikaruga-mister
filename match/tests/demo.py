"""tests for match/src/demo.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
from common import ARENA

STAGE = 0x8C1E7D24
UNK_51, UNK_52, UNK_54, UNK_58 = STAGE + 0x51 - 0x0, STAGE + 0x52, STAGE + 0x54, STAGE + 0x58
PLAYER_DIR = 0x8C1E7E84

SIGS = {'rand_seed_set': 'i'}


def demo_start(t):
    t.shallow = True
    r = t.rng
    words = [r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.randrange(0, 2000)]
    return [t.words(words + [r.getrandbits(32) for _ in range(4)])]


def demo_input(t):
    r = t.rng
    left = r.choice((0, 1, 2, 3, 6, 12))
    stream = t.bytes(bytes(r.randrange(256) for _ in range(left + 4)))
    t.poke32(UNK_54, stream)
    t.poke32(UNK_58, left)
    t.poke8(UNK_52, r.choice((0, 0, 1, 3)))
    t.poke8(UNK_51, r.randrange(256))
    for i in range(4):
        t.poke8(PLAYER_DIR + i, r.randrange(256))
    return [r.choice((0, 1))]

"""tests for match/src/score.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA

G_MODE_PREV, STAGE_UNK18, STAGE_FLAGS28, STAGE_FLAGS2A = 0x8C174E24, 0x8C1E7D3C, 0x8C1E7D4C, 0x8C1E7D4E
E4C, RANK_SET, RANK_POS, TABLE = 0x8C174E4C, 0x8C174E18, 0x8C1E7D40, 0x8C1E4060
TOTALS, CHAINS, CHAIN_MAX, RECS = 0x8C1E7D8C, 0x8C1E7D82, 0x8C1E7D86, 0x8C1E7D9C

SIGS = {}

UNREACHED = {}


def _stage(t, r):
    """the stage's totals, chains, longest chains and the records of the three groups, at random; returns the
    totals and the records' scores (as numbers)"""
    tot = [r.randrange(1 << 32) for _ in range(2)]
    for p in range(2):
        for j in range(4):
            t.poke8(TOTALS + 4 * p + j, (tot[p] >> (8 * j)) & 0xFF)
        for j in range(2):
            t.poke8(CHAINS + 2 * p + j, r.randrange(256))
            t.poke8(CHAIN_MAX + 2 * p + j, r.randrange(256))
    recs = bytearray(r.randrange(256) for _ in range(3 * 6 * 8))
    for i, b in enumerate(recs):
        t.poke8(RECS + i, b)
    scores = [[struct.unpack_from('<I', recs, 0x30 * g + 8 * k)[0] for k in range(6)] for g in range(3)]
    return tot, scores


def _add(a, b):
    """score_units_add on numbers: the tens of each, and the units added, 9 at most"""
    ua, ub = a % 10, b % 10
    return ((a - ua) + (b - ub) + min(9, ua + ub)) & 0xFFFFFFFF


def score_units_add(t):
    t.ret = 'r0'
    r = t.rng
    a = r.choice((r.randrange(0, 2000), r.randrange(0, 40), r.randrange(0, 1 << 31)))
    b = r.choice((r.randrange(0, 2000), r.randrange(0, 40), 9, 0, 19))
    return [a, b]


def score_record_stage(t):
    r = t.rng
    _stage(t, r)
    t.poke8(G_MODE_PREV, r.choice((5, 6, 7, 8, 9, 10)))
    return [r.randrange(2)]


def score_both(t):
    _stage(t, t.rng)
    return []


def rank_check(t):
    t.ret = 'r0'
    r = t.rng
    tot, scores = _stage(t, r)
    set_val = r.choice((0, 1, 2))
    t.poke8(RANK_SET, set_val)
    t.poke8(STAGE_UNK18, r.choice((0, 1, 1)))
    t.poke8(STAGE_FLAGS28, r.choice((0, 0, 0, 1)))
    pl = r.randrange(2)
    t.poke8(STAGE_FLAGS2A, r.choice((0, 0, 0, 1 << (pl ^ 1), 1 << pl)))
    t.poke8(G_MODE_PREV, r.choice((12, 6, 9, 10, 12)))
    t.poke8(E4C, r.choice((0, 0, 0, 1)))
    for k in range(6):
        t.poke8(RANK_POS + k, 0xFF)
    for g in range(3):                  # the records' scores: small (no board takes them) or large (the top)
        for k in range(6):
            v = r.choice((r.randrange(0, 0x3000), 0xFFFFFFF0 - r.randrange(0, 1 << 20), 0))
            for j in range(4):
                t.poke8(RECS + 0x30 * g + 8 * k + j, (v >> (8 * j)) & 0xFF)
            scores[g][k] = v
    for s in range(3):
        for b in range(12):
            for ee in range(20):
                v = r.randrange(0, 1 << 24)
                for j in range(4):
                    t.poke8(TABLE + s * 0xF00 + b * 0x140 + ee * 16 + j, (v >> (8 * j)) & 0xFF)
    # the joined records (group 2, as score_both makes them) planted as one board's score, so that an equal score
    # is passed over (a "<" must not become "<=")
    joined = [_add(tot[0], tot[1])] + [_add(scores[0][k], scores[1][k]) for k in range(1, 6)]
    k = r.randrange(6)
    for ee in range(20):                # the board's entry 0 is the equal score, the others all larger
        v = joined[k] if ee == 0 else 0xFFFFFFFF
        for j in range(4):
            t.poke8(TABLE + set_val * 0xF00 + (6 + k) * 0x140 + ee * 16 + j, (v >> (8 * j)) & 0xFF)
    return [pl]

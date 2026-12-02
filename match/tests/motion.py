"""tests for match/src/motion.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

BANKS = 0x8C1E3C44                      # the banks, 0x40 bytes each; +0x28 a bank's models (0x14 bytes each)


def _model(t, big=False):
    """a bank with models, each with motions of 1 to 300 frames (big: some with the top bit set, which the game
    converts as a signed int and corrects by 2**32); returns (bank << 16 | model, a motion's number,
    its frames)"""
    r = t.rng
    bank, nmodels, nmotions = r.randrange(5), r.randrange(1, 4), r.randrange(1, 4)
    frames = [[r.choice((1, 2, r.randrange(2, 300))) for _ in range(nmotions)] for _ in range(nmodels)]
    if big:
        frames = [[f | 0x80000000 if r.random() < 0.5 else f for f in row] for row in frames]
    entries = b''
    for m in range(nmodels):
        motions = t.words([t.words([r.getrandbits(32), frames[m][k], r.getrandbits(32)]) for k in range(nmotions)])
        entries += struct.pack('<5I', r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.getrandbits(32),
                               motions)
    t.poke32(BANKS + 0x40 * bank + 0x28, t.bytes(entries))
    m, k = r.randrange(nmodels), r.randrange(nmotions)
    return bank << 16 | m, k, frames[m][k]


def motion_last(t):
    t.ret = 'fr0'
    ident, k, _ = _model(t, big=True)
    return [ident, k]


def motion_step(t):
    """forwards and backwards, wrapping and stopping; frames near both ends, so that every branch is taken"""
    r = t.rng
    t.ret = 'r0'
    ident, k, n = _model(t)
    frame = r.choice((0.0, 0.5, n - 1.0, n - 1.5, r.uniform(0.0, n - 1.0)))
    return [r.getrandbits(32) & ~3 | r.randrange(4), ident, k, t.values([frame]),
            t.f(*r.choice(((0.0, 2.0), (-2.0, 0.0), (0.0, 0.0))))]

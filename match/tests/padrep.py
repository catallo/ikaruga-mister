"""tests for match/src/padrep.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
PADS = 0x8C174D70               # pad1_q: two Pad *; +8 the buttons held
COUNT, OUT = 0x8C1E7CD0, 0x8C1E7D0C


def pad_repeat_update(t):
    # each button held or not, its count 0, 15, or in between (with some above 15 and the junk bits of +8)
    for i in range(2):
        pad = t.buf(0x34)
        t.poke32(PADS + 4 * i, pad)
        t.mem[pad - 0x8CD00000 + 8:pad - 0x8CD00000 + 12] = t.rng.getrandbits(32).to_bytes(4, 'little')
    for i in range(22):
        t.poke8(COUNT + i, t.rng.choice((0, 0, 1, 7, 14, 15, 15, 16, 0xFF)))
    t.poke32(OUT, t.rng.getrandbits(32))
    t.poke32(OUT + 4, t.rng.getrandbits(32))
    return [t.u32(0, 1)]

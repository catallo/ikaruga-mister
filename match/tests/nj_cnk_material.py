"""tests for match/src/nj_cnk_material.c (tools/difftest.py; match/GUIDE.md says how they are written). The material
chunk's words are random; the type is each of 0x10 to 0x17 in turn (and a few others, whose bits 0 to 2 of type - 0x10 are
what counts); the buffers are null or not (the diffuse never null with the constant material's flag, which stores to it
without looking); nj_flags has bits 4 and 5 each way and bit 15 (the blend's override) too. The blend runs deep."""
NJ_PARAM, NJ_FLAGS, OVERRIDE, CONST = 0x8C11ECC8, 0x8C11EB6C, 0x8C11EBA0, 0x8C11EB90
COUNTS = {}


def _k(name, n=56):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def njCnkSetMaterial(t):
    k = _k('njCnkSetMaterial')
    r = t.rng
    flags_bits = (0, 0x10, 0x20, 0x30, 0x8000, 0x8020, 0x8010)[k % 7] | (r.getrandbits(32) & ~0x8030)
    head = (r.getrandbits(8) << 8 | (0x10 + k % 8 if k < 56 else r.choice((0x10, 0x11, 0x12, 0x13, 0x14, 0x17, 0x0F, 0x18,
                                                                           0x28, 0x1C, 0x00)))) & 0xFFFF
    if r.random() < 0.5:
        head |= r.getrandbits(16) << 16
    t.poke32(NJ_FLAGS, flags_bits)
    t.poke32(NJ_PARAM, t.words([r.getrandbits(32) for _ in range(8)]))
    t.poke32(OVERRIDE, r.getrandbits(32))
    for i in range(4):
        t.pokef(CONST + 4 * i, r.uniform(0.0, 1.0))
    p = t.words([r.getrandbits(32) for _ in range(6)])
    dif = 0 if (r.random() < 0.3 and not flags_bits & 0x10) else t.buf(16)
    amb = 0 if r.random() < 0.3 else t.buf(16)
    spec = 0 if r.random() < 0.3 else t.buf(16)
    return [head, p, dif, amb, spec]


njCnkSetMaterial.calls = 56        # the type (k mod 8) and the flags (k mod 7) go through every pair

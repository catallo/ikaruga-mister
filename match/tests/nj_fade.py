"""tests for match/src/nj_fade.c (tools/difftest.py; match/GUIDE.md says how they are written). njFadeEnable and
njFadeDisable run njFogMode (the game's code, deep). njExecuteFade's fog table goes to Kamui's kmSetFogTable, which
needs the hardware, so that call is noted with the 512 bytes of the table (a local of the routine) and not run."""
SIGS = {'kmSetFogTable': 'b512'}          # the table (512 bytes, filled by the routine): its contents are compared
NJ_PARAM = 0x8C11ECC8                    # the PVR parameter block: njFogMode sets its word 2 (the fog bits)


def _param(t):
    t.poke32(NJ_PARAM, t.words([t.rng.getrandbits(32) for _ in range(8)]))


def njFadeEnable(t):
    _param(t)
    return []


def njFadeDisable(t):
    _param(t)
    return []


def njExecuteFade(t):
    t.shallow = True
    return [t.f(-2.0, 2.0)]

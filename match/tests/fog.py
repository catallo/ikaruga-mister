"""tests for match/src/fog.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

FOG_FADE, FOG_MODE, FOG_ON = 0x8C175410, 0x8C175414, 0x8C175418

SIGS = {
    'njFadeDisable': '', 'njSetFogColor': 'i', 'njSetFogTable': 'p', 'njExecuteFade': 'f',
    'njGenerateFogTable3': 'pff',
}


def fog_off(t):
    t.shallow = True
    t.poke8(FOG_MODE, t.rng.choice((0, 1, 2, 0xFF)))
    t.poke8(FOG_ON, 1)
    return []


def fog_range(t):
    t.shallow = True
    return [t.f(-1000.0, 0.0), t.f(-60000.0, -1000.0)]


def fog_color(t):
    t.shallow = True
    return [t.rng.getrandbits(32), t.rng.getrandbits(32), t.rng.getrandbits(32)]


def fog_eor(t):
    t.shallow = True
    t.poke8(FOG_ON, t.rng.choice((0, 1, 1, 0x80)))
    t.poke8(FOG_MODE, t.rng.choice((0, 1, 2, 0xFF)))
    t.pokef(FOG_FADE, t.rng.uniform(0.0, 1.0))
    return []


def fog_fade_set(t):
    return [t.f(0.0, 1.0)]

"""tests for match/src/stage5_fade_b.c (tools/difftest.py; match/GUIDE.md says how they are written). The fog and light fades
are the game's own code (fog_fade_to is run, as stage5_fog_a's test does; light_fade_to is shallow, its task is the light's).
The entries 8C0C2430 and 8C0C2534 fall into their bodies, which the deep run covers. Straight-line: each call runs it all."""

SIGS = {'light_fade_to': 'b52i'}


def stage5_fog_b(t):
    return []


def stage5_light_b(t):
    t.shallow = True
    return []


def stage5_fog_c(t):
    return []

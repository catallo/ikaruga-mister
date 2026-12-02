"""tests for match/src/stage3.c (tools/difftest.py; match/GUIDE.md says how they are written). The presets call the
game's fog, light, sound and wipe routines: shallow, with what each is given noted (the arrays by their bytes). The
start also runs shallow, with the practice flags, the attract and the play mode poked to every case."""

G_ATTRACT = 0x8C174E48               # g_attract_q
PRACTICE = 0x8C174E4C                # DAT_8c174e4c: the players' mode
FLAGS_34 = 0x8C174E34                # DAT_8c174e34: bits 0 and 1 cleared by the practice flags
FLAGS_50 = 0x8C174E50                # DAT_8c174e50: cleared at the start

SIGS = {
    'light_fade_to': 'b52i', 'snd_midi_play': 'pi>i', 'snd_midi_play_wait': 'ii>i',
    'snd_midi_vol': 'iii', 'wipe_create': 'i', 'sfx_bank_load_q': 'pi>i', 'fade_set': 'iiii',
    'fade_start': 'iiiii>p', 'stage_begin_q': 'p',
}


def _quiet(t):
    t.shallow = True
    t.ret = None
    return []


def stage3_fog_a(t):
    """deep: the entry runs into 8C0AC458 and the fog's own code (fog_fade_to) in both runs"""
    return []


def stage3_fog_b(t):
    """deep, as stage3_fog_a: the entry runs into 8C0AC550 and fog_fade_to in both runs"""
    return []


def stage3_light_a(t):
    return _quiet(t)


def stage3_light_b(t):
    return _quiet(t)


def stage3_music(t):
    return _quiet(t)


def stage3_music_quiet(t):
    return _quiet(t)


def stage3_wipe(t):
    return _quiet(t)


def stage3_music_boss(t):
    return _quiet(t)


def stage3_start(t):
    t.shallow = True
    t.ret = 'r0'                     # the scene's next mode (mode_start keeps it): 0
    t.poke8(G_ATTRACT, t.rng.choice((0, 1, 0)))
    t.poke8(PRACTICE, t.rng.choice((0, 1, 2, 3, 0xFC, 0)))
    t.poke8(FLAGS_34, t.rng.getrandbits(8))
    t.poke8(FLAGS_50, t.rng.getrandbits(8))
    return []

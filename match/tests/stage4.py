"""tests for match/src/stage4.c (tools/difftest.py; match/GUIDE.md says how they are written). The fog presets are shallow:
the fog's arrays are compared by their contents (b24i); the banks, the
sound calls, the wipe and the start are shallow, with what each callee is given noted. stage4_init is shallow: its
fog calls are noted, and the stage's bytes it writes and the light are compared as memory. The fall-through entries
(8C0B7C68 and the rest) run their bodies in the game's run, so each entry's test is the same routine on the body."""

G_ATTRACT = 0x8C174E48               # g_attract_q
PRACTICE = 0x8C174E4C                # DAT_8c174e4c: the players' mode
FLAGS_34 = 0x8C174E34                # DAT_8c174e34: bits 0 and 1 cleared by the practice flags
FLAGS_50 = 0x8C174E50                # DAT_8c174e50: cleared at the start

SIGS = {
    'bank_load_ex': 'ipip>i', 'sfx_bank_load_q': 'pi>i', 'fog_range': 'ff', 'fog_color': 'iii',
    'fog_fade_set': 'f', 'light_fade_to': 'b52i', 'snd_midi_play_wait': 'ii>i', 'snd_midi_play': 'pi>i',
    'snd_shot_play': 'pi>i', 'snd_midi_vol': 'iii', 'wipe_create': 'i', 'fade_set': 'iiii',
    'fade_start': 'iiiii>p', 'stage_begin_q': 'p', 'stage4_load_all': '', 'stage4_load_bg00': 'i',
    'stage4_load_obj00': 'i', 'stage4_load_obj01': 'i', 'stage4_init': '',
}


def _quiet(t):
    t.shallow = True
    return []


def _async(t):
    t.shallow = True
    return [t.u32(0, 1)]


def stage4_load_bg00(t):
    return _async(t)


def stage4_load_obj00(t):
    return _async(t)


def stage4_load_obj01(t):
    return _async(t)


def stage4_load_all(t):
    t.shallow = True
    return []


def stage4_init(t):
    t.shallow = True
    return []


def _fog(t, args=()):
    return list(args)


def stage4_fog_a(t):
    return _fog(t)


def stage4_fog_b(t):
    return _fog(t)


def stage4_fog_c(t):
    return _fog(t)


def stage4_fog_d(t):
    return _fog(t)


def stage4_fog_e(t):
    return _fog(t)


def stage4_fog_f(t):
    return _fog(t)


def stage4_music(t):
    return _quiet(t)


def stage4_wipe(t):
    return _quiet(t)


def stage4_music_101(t):
    return _quiet(t)


def stage4_music_102(t):
    return _quiet(t)


def stage4_music_100(t):
    return _quiet(t)


def stage4_shot_101(t):
    return _quiet(t)


def stage4_music_103(t):
    return _quiet(t)


def stage4_music_boss(t):
    return _quiet(t)


def stage4_music_quiet(t):
    return _quiet(t)


_CALLS = [0]

# the practice flags and DAT_8c174e34 by call: each practice value with flags that have both bits set, clear, or
# only the bit it clears (so a mask that clears the other bit too shows), in the attract and in play
START_CASES = [(0, 0, 0xFF), (0, 1, 0xFF), (1, 1, 0xFF), (0, 2, 0xFF), (1, 2, 0x00), (0, 3, 0xFF), (0, 0xFC, 0xFF),
               (1, 0xFC, 0x03), (0, 2, 0x01), (1, 2, 0x02), (0, 1, 0x02), (1, 1, 0x01), (0, 0, 0x03), (1, 3, 0x03)]


def stage4_start(t):
    t.shallow = True
    _CALLS[0] += 1
    attract, practice, flags = START_CASES[_CALLS[0] % len(START_CASES)]
    t.poke8(G_ATTRACT, attract)
    t.poke8(PRACTICE, practice)
    t.poke8(FLAGS_34, flags)
    t.poke8(FLAGS_50, t.rng.getrandbits(8))
    t.ret = 'r0'                         # the scene's next mode (mode_start keeps it): 0
    return []

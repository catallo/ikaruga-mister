"""tests for match/src/stage5_begin.c (tools/difftest.py; match/GUIDE.md says how they are written). stage5_start is straight
line apart from the attract and practice flags: its callees (the sound bank, the fade, the objects, the script) are shallow and
noted with their arguments; the state it writes is compared as memory. stage5_sound is one call, shallow."""

SIGS = {
    'sfx_bank_load_q': 'pi>i', 'fade_set': 'iiii', 'fade_start': 'iiiii>p', 'stage5_load_obj03': 'i',
    'stage_begin_q': 'p', 'snd_midi_play': 'pi>i',
}

G_ATTRACT = 0x8C174E48                  # g_attract_q
PLAY_MODE = 0x8C174E4C                  # DAT_8c174e4c: the players' mode
FLAGS_34 = 0x8C174E34                   # DAT_8c174e34: bits 0 and 1 cleared by the practice flags
PLAYERS_Q = 0x8C174E50                  # play_players_q: cleared at the start

_CALLS = {'stage5_start': 0}


def stage5_start(t):
    """attract 0 and 1, the players' mode 0 to 3 (each of its bits both ways over the 25 calls)"""
    t.shallow = True
    _CALLS['stage5_start'] += 1
    k = _CALLS['stage5_start'] % 8
    t.poke8(G_ATTRACT, 1 if k in (0, 5, 6) else 0)
    t.poke8(PLAY_MODE, (k * 3) % 4)
    t.poke8(FLAGS_34, t.rng.getrandbits(8))
    t.poke8(PLAYERS_Q, t.rng.getrandbits(8))
    return []


def stage5_sound(t):
    t.shallow = True
    return []

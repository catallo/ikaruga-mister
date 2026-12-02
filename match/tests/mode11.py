"""tests for match/src/mode11.c (tools/difftest.py; match/GUIDE.md says how they are written). The stage's calls (the
sound banks and sounds, the fades, the stage's script, the demo) are shallow: noted with their arguments, with the
results the test chooses. The attract flag (g_attract_q) decides the branches: set on every other call."""

G_ATTRACT = 0x8C174E48
SS_NEXT = 0x8C1E7D38                    # stage_state_q.next_mode
PLAY_PLAYERS = 0x8C174E50
DAT_175098 = 0x8C175098

SIGS = {
    'sfx_bank_load_q': 'pi>i', 'fade_set': 'iiii', 'fade_start': 'iiiii>p', 'stage_begin_q': 'p', 'demo_start': 'p',
    'snd_midi_play': 'pi>i', 'snd_shot_stop': 'i', 'snd_stop_all': '',
}
_CALLS = {}


def _next(name):
    """which call of this routine's test this is, counted per routine (from 1)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name]


def mode11_handler(t):
    """mode 11 starts: the next scene is 6 in a game, 4 in the attract; the other calls are noted"""
    t.shallow = True
    t.poke8(G_ATTRACT, _next('mode11_handler') % 2)
    t.poke8(SS_NEXT, t.rng.getrandbits(8))
    t.poke8(PLAY_PLAYERS, t.rng.getrandbits(8))
    t.ret = 'r0'
    return []


def stage_fade_out(t):
    """the screen's state is cleared and the fades are noted"""
    t.shallow = True
    t.poke32(DAT_175098, t.rng.getrandbits(32))
    t.ret = None
    return []


def stage_snd_stop(t):
    """in a game every sound stops; in the attract the one-shot port 7 stops"""
    t.shallow = True
    t.poke8(G_ATTRACT, _next('stage_snd_stop') % 2)
    t.ret = None
    return []

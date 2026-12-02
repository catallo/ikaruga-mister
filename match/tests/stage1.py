"""tests for match/src/stage1.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

STAGE_STATE = 0x8C1E7D24             # stage_state_q: +0x14 the next scene, +0x15 the fade-in flag
G_ATTRACT = 0x8C174E48               # g_attract_q
PRACTICE = 0x8C174E4C                # DAT_8c174e4c: the practice flags
FLAGS_34 = 0x8C174E34                # DAT_8c174e34: bits 0 and 1 cleared by the practice flags
FLAGS_50 = 0x8C174E50                # DAT_8c174e50: cleared at the start

SIGS = {
    'bank_free': 'i', 'stage_load_obj00': 'i', 'stage_load_obj01': 'i', 'stage_load_bg01': 'i',
    'stage_load_bg02': 'i', 'stage_load_bg02b': 'i', 'stage_load_bg03': 'i', 'stage_load_boss': 'i',
    'snd_midi_play': 'pi>i', 'sfx_bank_load_q': 'pi>i', 'fade_set': 'iiii', 'fade_start': 'iiiii>p',
    'stage_begin_q': 'p', 'demo_start': 'p',
}


def _none(t):
    t.shallow = True
    t.ret = None
    return []


def stage1_free_obj01(t):
    return _none(t)


def stage1_load_obj01_bg01(t):
    return _none(t)


def stage1_load_obj00_bg02(t):
    return _none(t)


def stage1_free_bg01(t):
    return _none(t)


def stage1_load_bg03(t):
    return _none(t)


def stage1_free_obj00_bg02(t):
    return _none(t)


def stage1_load_boss(t):
    return _none(t)


def stage1_music(t):
    return _none(t)


def stage1_start(t):
    t.shallow = True
    t.ret = 'r0'
    t.poke8(STAGE_STATE + 0x15, t.rng.choice((0, 1, 0, 2)))
    t.poke8(G_ATTRACT, t.rng.choice((0, 1, 0)))
    t.poke8(PRACTICE, t.rng.choice((0, 1, 2, 3, 0xFC, 0)))
    t.poke8(FLAGS_34, t.u32(0, 255))
    t.poke8(FLAGS_50, t.u32(1, 255))
    return []

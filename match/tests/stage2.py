"""tests for match/src/stage2.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

STAGE_STATE = 0x8C1E7D24             # stage_state_q: +0x14 the next scene
G_ATTRACT = 0x8C174E48               # g_attract_q
PRACTICE = 0x8C174E4C                # DAT_8c174e4c: the practice flags
FLAGS_34 = 0x8C174E34                # DAT_8c174e34: bits 0 and 1 cleared by the practice flags
FLAGS_40 = 0x8C174E40
FLAGS_50 = 0x8C174E50                # DAT_8c174e50: cleared at the start
MODE_4C = 0x8C174E4C                 # DAT_8c174e4c (PRACTICE, the mode byte)
SHIPS = 0x8C1E7E88                   # ships_q: 4-byte pointers, by player
SCORE = 0x8C1E7D8C                   # score_total[2]
STAGE = 0x8C1E7D24                   # stage_state_q
DIR = 0x8C1E7E84                     # player_dir_q: each player's direction byte

from common import ARENA

SIGS = {
    'bank_load_ex': 'ipip>i', 'bank_free': 'i', 'wipe_create': 'i', 'snd_midi_play': 'pi>i',
    'snd_midi_play_wait': 'ii>i', 'snd_midi_vol': 'iii', 'fog_range': 'ff', 'fog_color': 'iii',
    'fog_fade_set': 'f', 'fog_fade_to': 'b24i', 'light_fade_to': 'b52i', 'sfx_bank_load_q': 'pi>i',
    'fade_set': 'iiii', 'fade_start': 'iiiii>p', 'stage_begin_q': 'p', 'demo_start': 'p',
    'stage2_load_obj00': 'i', 'stage2_load_obj01': 'i', 'stage2_load_bg00': 'i', 'stage2_load_bg00b': 'i',
    'stage2_load_bg01': 'i', 'stage2_load_boss': 'i', 'rand_f': '>f', 'hud_point_turn': 'pp',
    'stage2_hud_pair_a': 'pi', 'stage2_hud_pair_b': 'pi', 'hit_list_add': 'ip', 'njSetMatrix': 'ip',
    'njTranslateEx': 'p', 'njRotateX': 'ii', 'njRotateY': 'ii', 'njRotateZ': 'ii', 'njScale': 'ifff',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'model_draw_nodes_motion': 'fiippi',
}


def _none(t):
    t.shallow = True
    t.ret = None
    return []


def _async(t):
    t.shallow = True
    t.ret = None
    return [t.u32(0, 1)]


def stage2_load_obj00(t):
    return _async(t)


def stage2_load_obj01(t):
    return _async(t)


def stage2_load_bg00(t):
    return _async(t)


def stage2_load_bg00b(t):
    return _async(t)


def stage2_load_bg01(t):
    return _async(t)


def stage2_load_boss(t):
    return _async(t)


def stage2_load_first(t):
    return _none(t)


def stage2_free_bg00(t):
    return _none(t)


def stage2_load_bg00b_now(t):
    return _none(t)


def stage2_free_bg00b(t):
    return _none(t)


def stage2_load_late(t):
    return _none(t)


def stage2_free_obj(t):
    return _none(t)


def stage2_load_boss_bank(t):
    return _none(t)


def stage2_env_start(t):
    return _none(t)


def stage2_fog_dusk(t):
    # Ghidra splits this routine: its first instructions are a 4-byte function that falls into the next,
    # so the run is deep (the fog's fade routine runs for real), not shallow
    t.ret = None
    return []


def stage2_fog_dusk_far(t):
    # Ghidra splits this routine: its first instructions are a 4-byte function that falls into the next,
    # so the run is deep (the fog's fade routine runs for real), not shallow
    t.ret = None
    return []


def stage2_light_dusk(t):
    return _none(t)


def stage2_fog_night(t):
    # Ghidra splits this routine: its first instructions are a 4-byte function that falls into the next,
    # so the run is deep (the fog's fade routine runs for real), not shallow
    t.ret = None
    return []


def stage2_env_night(t):
    return _none(t)


def stage2_music(t):
    t.poke8(G_ATTRACT, t.rng.choice((0, 1, 0)))
    return _none(t)


def stage2_music_quiet(t):
    return _none(t)


def stage2_music_boss(t):
    return _none(t)


def stage2_wipe(t):
    return _none(t)


def stage2_start(t):
    t.shallow = True
    t.ret = 'r0'
    t.poke8(G_ATTRACT, t.rng.choice((0, 1, 0)))
    t.poke8(FLAGS_40, t.rng.choice((0, 1, 0, 2)))
    t.poke8(PRACTICE, t.rng.choice((0, 1, 2, 3, 0xFC, 0)))
    t.poke8(FLAGS_34, t.rng.getrandbits(8))
    t.poke8(FLAGS_50, t.rng.getrandbits(8))
    return []


def stage2_hud_pair_a(t):
    t.shallow = True
    t.ret = None
    base = t.buf(0x200)
    return [base, t.rng.randrange(0, 16)]


def stage2_hud_pair_b(t):
    t.shallow = True
    t.ret = None
    base = t.buf(0x200)
    return [base, t.rng.randrange(0, 16)]


def _part(t, flag):
    """a part's work (junk, the same in both runs) with its flag byte at +flag: 0 (not drawn or hit), 1 and 2 (turned),
    3 (nothing drawn), 4 (drawn, not turned)"""
    t.shallow = True
    t.ret = None
    obj = t.buf(0x600)
    t.mem[obj - ARENA + flag] = t.rng.choice((0, 1, 2, 3, 4, 0))
    return [obj]


def stage2_part_a0_hit(t):
    return _part(t, 0x94)


def stage2_part_a0_draw(t):
    return _part(t, 0x94)


def stage2_part_a1_hit(t):
    return _part(t, 0x95)


def stage2_part_a1_draw(t):
    return _part(t, 0x95)


def stage2_part_b0_hit(t):
    return _part(t, 0x14)


def stage2_part_b0_draw(t):
    return _part(t, 0x14)


def stage2_part_b1_hit(t):
    return _part(t, 0x15)


def stage2_part_b1_draw(t):
    return _part(t, 0x15)


def stage2_wings_start(t):
    t.ret = None
    for pl in (0, 1):
        t.poke32(SHIPS + 4 * pl, t.buf(0x140))
    t.poke8(MODE_4C, t.rng.choice((0, 1, 2, 3, 3, 0xFC)))
    t.poke32(SCORE, t.rng.getrandbits(32))
    t.poke32(SCORE + 4, t.rng.getrandbits(32))
    t.poke8(STAGE + 0x2C, t.rng.getrandbits(8))
    for i in range(4):
        t.poke8(DIR + i, t.rng.getrandbits(8))
    return []

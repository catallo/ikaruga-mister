"""tests for match/src/game.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools

from main import _addr, _fakes, _results        # callees faked in the program itself: see match/tests/main.py

SW_SERVICE, SW_TEST, PADS, GLOBALS, GLOBALS_END = 0x8C174D68, 0x8C174D6C, 0x8C174D70, 0x8C174D68, 0x8C174E58
COUNT_A, COUNT_B, FRAME, FRAME_RUN = 0x8C174DEC, 0x8C174DF8, 0x8C174E00, 0x8C174E04
MODE_PREV, MODE, PAUSE_SOUNDS, PAUSE_END, FLAGS_E34 = 0x8C174E24, 0x8C174E28, 0x8C174E2C, 0x8C174E30, 0x8C174E34
COUNT_STOP, PAUSED, ATTRACT = 0x8C174E38, 0x8C174E3C, 0x8C174E48
MAIN_QUIT, FLAG_1E7CC8, BYTE_1E405D = 0x8C14B5AC, 0x8C1E7CC8, 0x8C1E405D
FADE_QUAD, FADE_LOCK, FADE_BUSY, BYTE_175094, LONG_175098 = 0x8C0DD9DC, 0x8C175408, 0x8C17540C, 0x8C175094, 0x8C175098

SIGS = {
    # Sega's libraries
    'syMemSet': 'pii',
    # Sega's NAOMI library, not named yet: nlaGetCreditConf, nlaChangeCreditSequence, nlaGetCreditData
    'FUN_8c07284e': '>p', 'FUN_8c073384': 'ii', 'FUN_8c073244': 'p',
    # the game's: rand_seed_set, task_lists_init, screen_init, disc_init, snd_init, light_init, three not named
    # yet (game_init); snd_midi_pause, snd_shot_pause, snd_midi_resume, snd_shot_resume (pause_update)
    'FUN_8c079524': 'i', 'FUN_8c0792ec': '', 'FUN_8c07a2e4': '', 'FUN_8c07ea40': '', 'FUN_8c07d710': '',
    'FUN_8c07d054': '', 'FUN_8c07fb6c': '', 'FUN_8c07fbac': '', 'FUN_8c07fba8': '', 'FUN_8c07def8': '>i',
    'FUN_8c07e2c8': '>i', 'FUN_8c07df2c': '>i', 'FUN_8c07e2fc': '>i',
}


def _junk(t, lo, hi):
    for a in range(lo, hi):
        t.poke8(a, t.rng.getrandbits(8))


def game_init(t):
    # every variable it sets holds something else before; the calls are noted with their arguments
    t.shallow = True
    _junk(t, GLOBALS, GLOBALS_END)
    t.poke8(FLAG_1E7CC8, t.rng.getrandbits(8))
    t.ret = 'r0'
    return []


def mode_start(t):
    # deep: the fade's two routines are run, the rest are faked, so the two waits for the Maple bus go round
    # a different number of times each call and the scene's routine gives back the new g_mode
    _junk(t, MODE_PREV, ATTRACT)
    t.poke8(FLAG_1E7CC8, t.rng.choice((0, 1, 1, 1, 2)))
    t.poke8(BYTE_1E405D, t.rng.choice((0, 1, 1, 1, 2)))
    t.poke8(BYTE_175094, t.rng.getrandbits(8))
    t.poke32(LONG_175098, t.rng.getrandbits(32))
    t.poke8(FADE_LOCK, t.rng.getrandbits(8))
    t.poke8(FADE_BUSY, t.rng.getrandbits(8))
    for i in range(4):
        t.poke32(FADE_QUAD + 16 * i + 12, t.rng.getrandbits(32))
    handler = t.rng.choice(('mode01_boot', 'mode02_title', 'stage1_start'))
    _fakes(t, {'FUN_8c0716be': 0, 'task_list_free': 2, 'FUN_8c07f2fc': 0, 'FUN_8c07f6bc': 1, 'FUN_8c07d8c4': 1,
               'FUN_8c073206': 0, handler: 0}, _results(t, values=(0, 0, 0, 1, 1, 2, 3, 0x10C)))
    return [_addr(handler)]


# pause_update's cases, one a call, in turn: paused (g_paused_q 1) with pause_end set or not, the sounds held or
# not, in scene 11, 12 or 6; then not paused, and counting down to the pause
_pauses = itertools.cycle([(1, end, sounds, scene) for end in (0, 1, 0x80) for sounds in (0, 1)
                           for scene in (11, 12, 6)] + [(0, 0, 0, 6), (2, 1, 1, 11), (5, 0, 1, 4), (0xFF, 1, 0, 11)])


def pause_update(t):
    t.shallow = True
    paused, end, sounds, scene = next(_pauses)
    t.poke8(PAUSED, paused)
    t.poke8(PAUSE_END, end)
    t.poke8(PAUSE_SOUNDS, sounds)
    t.poke8(MODE_PREV, scene)
    return []


def game_frame(t):
    # deep, every callee faked: attract_input_q's result decides whether the frame is run at all
    t.poke8(PAUSED, t.rng.choice((0, 0, 1, 1, 2)))
    t.poke8(COUNT_STOP, t.rng.choice((0, 0, 1, 0x40)))
    t.poke8(ATTRACT, t.rng.choice((0, 1, 1)))
    t.poke8(MODE_PREV, t.rng.choice((4, 4, 2, 6, 11)))
    for a in (COUNT_A, COUNT_A + 4, COUNT_B, FRAME_RUN, MAIN_QUIT):
        t.poke32(a, t.rng.choice((0, 0, 0xFFFFFFFF, t.rng.getrandbits(32))))
    _junk(t, SW_SERVICE, SW_TEST + 4)
    t.poke8(SW_TEST + 2, t.rng.choice((0, 0, 1, 1)))
    _fakes(t, {'pause_update': 0, 'attract_input_q': 0, 'FUN_8c07e47c': 0, 'njUnitMatrix': 1, 'task_update_list': 1,
               'njStartDraw': 0, 'FUN_8c07cebc': 0, 'task_draw_list': 1, 'FUN_8c07d0b4': 0, 'FUN_8c080370': 1,
               'FUN_8c0801d4': 0, 'fade_draw': 0, 'njRender': 0, 'tex_reload_flush': 0},
           _results(t, values=(0, 0, 0, 0, 1, 2)))
    return []


# mode_frame has no test: it matches. (It could not have one as tools/difftest.py is: its switch is a jump table,
# and the table of our copy is filled in with addresses in the game's own routine, so ours would run the game's
# cases.)

"""tests for match/src/hold_side.c (tools/difftest.py; match/GUIDE.md says how they are written). The holding thing's work (0x290
bytes, its header before it) is built with its sides, frame, places, angles, goals and junk; the two ships are Player blobs
(0x134 bytes, as ship_pull's test has them) in the ships table; the flares (0xA0 bytes, state at +0x26) and the waves are
junk buffers the work points at. task_create, task_end and snd_midi_play are recorders (_Calls): they note their arguments
and return a chosen value. The two wave makers, hold_draw's and the update's addresses and the rest run as the game's."""
import struct

from model import _Calls

SHIPS = 0x8C1E7E88                       # the two ships' Player pointers (ships_q)
PLAY_MODE, SCORES, PLAYER_DIR = 0x8C174E4C, 0x8C1E7D8C, 0x8C1E7E84
PLAY_PLAYERS, STAGE_FLAGS = 0x8C174E50, 0x8C1E7D50      # play_players_q; stage_state_q +0x2C (flags[6])
TASK_CREATE, TASK_END, SND_MIDI_PLAY = 0x8C079314, 0x8C079474, 0x8C07DD44
WAVE_FLASH, WAVE_FADE = 0x8C0CD658, 0x8C0CD710
SIGS = {}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once, whatever the random
    numbers): counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _ship(t, colour=None, speed=None):
    """a ship's Player (0x134 bytes): colour (+6), move speed (+0x3C), place (+0x60) and angles (+0x84 to +0x8C) set;
    the header before it"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    b[6] = colour if colour is not None else t.u32(0, 1)
    struct.pack_into('<f', b, 0x3C, speed if speed is not None else t.rng.choice((0.0, 0.01, 0.5, 1.0, -0.5)))
    struct.pack_into('<3f', b, 0x60, f(-30, 30), f(-40, 40), f(-2, 2))
    struct.pack_into('<3i', b, 0x84, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                     t.rng.randint(-0x8000, 0x8000))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _ships(t, colours=(None, None), speeds=(None, None)):
    """the two ships in the ships table"""
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t, colours[p], speeds[p]))


def _flare(t, state):
    """a flare (0xA0 bytes): its state at +0x26"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xA0))
    b[0x26] = state & 0xFF
    return t.bytes(bytes(b))


def _hold(t, sides, frame, progress=None):
    """the holding thing's work (0x290 bytes, its header before it): the state, the sides, the frame, the places, angles,
    starts, goals, the angles, the progress, the points and the matrices junk; the flares' and the waves' pointers are
    junk buffers (each flare's state set); the burst flags 0"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x290))
    b[0] = t.rng.randint(0, 5)
    b[1] = sides[0] & 0xFF
    b[2] = sides[1] & 0xFF
    struct.pack_into('<H', b, 6, frame & 0xFFFF)
    struct.pack_into('<6f', b, 8, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x20, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6f', b, 0x38, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6f', b, 0x50, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x68, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x80, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<i', b, 0x98, progress if progress is not None else t.rng.randint(0, 0x200))
    struct.pack_into('<6f', b, 0xA0, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<32f', b, 0xB8, *[f(-1, 1) for _ in range(32)])
    b[0x150] = 0
    b[0x151] = 0
    for k in range(2):
        struct.pack_into('<I', b, 0x138 + 4 * k, _flare(t, t.rng.randint(0, 5)))
        struct.pack_into('<I', b, 0x140 + 4 * k, _flare(t, t.rng.randint(0, 5)))
        struct.pack_into('<I', b, 0x148 + 4 * k, t.buf(0x68))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _sides(n):
    """the sides for call n: each of the two sides off (-1), colour 0 or 1, over the 9 combinations"""
    return ((-1, 0, 1)[n % 3], (-1, 0, 1)[(n // 3) % 3])


def _k(n):
    """the side k of call n: 0 or 1, with the bit above a byte (0x100) set on some calls: the routine takes its low byte"""
    return (n % 2) | (0x100 if (n // 2) % 3 == 0 else 0)


# -- hold_follow ------------------------------------------------------------------------------------------------
def hold_follow(t):
    """the ship's speed above 0 (copied, and down by 0.025 to 0 when it ends there) or not; each side on or off"""
    n = _next('hold_follow')
    _ships(t, speeds=((0.0, 0.01, 0.5, 1.0, -0.5, 0.025)[n % 6], (0.5, 0.025, 0.0, 1.0)[n % 4]))
    t.ret = None
    return [_k(n), _hold(t, _sides(n), 0)]


# -- hold_stow --------------------------------------------------------------------------------------------------
def hold_stow(t):
    """a side on (either colour) or off: the start, goal and angles from the tables"""
    n = _next('hold_stow')
    _ships(t)
    t.ret = None
    return [_k(n), _hold(t, _sides(n), 0)]


# -- hold_wave_step ---------------------------------------------------------------------------------------------
# (k, the side's colour, the frame, the ship's colour): the flash and the fade of each side (frames 8 and 32, or 38
# and 62 for side 1), frames around them, the sides off, and both ship colours
WAVE_CASES = [(k, s, f, c) for k in (0, 1) for c in (0, 1) for (s, f) in
              ((0, 8), (0, 32), (1, 38), (1, 62), (0, 7), (1, 8), (0, 40), (-1, 8), (1, 32))]


def hold_wave_step(t):
    """the flash is made at frame 8 (38 for side 1) and the fade at 32 (62), the flash ended, the flares up and the sound
    plays (the wave makers run as the game's)"""
    n = _next('hold_wave_step')
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    c.replace(SND_MIDI_PLAY, 'pi', tag=2)
    k, s, frame, colour = WAVE_CASES[n % len(WAVE_CASES)]
    colours = [1 - colour, 1 - colour]
    colours[k & 1] = colour
    _ships(t, colours=tuple(colours))
    sides = [-1, -1]
    sides[k & 1] = s
    t.ret = None
    return [k, _hold(t, sides, frame)]


# -- hold_release -----------------------------------------------------------------------------------------------
def hold_release(t):
    """a side on (either colour) or off: its start from its place, its goal by side (-10 or 10), its angles"""
    n = _next('hold_release')
    _ships(t)
    t.ret = None
    return [_k(n), _hold(t, _sides(n), 0)]


# -- hold_make --------------------------------------------------------------------------------------------------
def _start(t, n):
    """the play mode, the scores, the stage flags, the direction bytes and the ships for call n: play mode 3 with the
    scores below, above and equal, and the other modes (each player's bits)"""
    mode = (3, 3, 3, 0, 1, 2, 3, 5, 6, 4, 0, 1)[n % 12]
    t.poke8(PLAY_MODE, mode)
    a = t.rng.randint(0, 0xFFFF)
    if n % 3 == 0:
        b = a + t.rng.randint(1, 0xFFFF)            # the second score above: side 0 takes colour 1
    elif n % 3 == 1:
        b = a                                       # equal: side 1 takes colour 1
    else:
        b = t.rng.randint(0, a)
    t.poke32(SCORES, a)
    t.poke32(SCORES + 4, b)
    t.poke8(STAGE_FLAGS, t.rng.getrandbits(8))
    t.poke8(PLAY_PLAYERS, t.rng.getrandbits(8))
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t))
    for k in range(4):
        t.poke8(PLAYER_DIR + k, t.rng.getrandbits(8))


def hold_make(t):
    """the task's work from task_create (recorded; none for 1 call in 5: the make gives nothing) with the sides, the
    flares of side 0 and 1 cleared, the ships' flags and the direction bytes, play_players_q 3 and the stage flags"""
    n = _next('hold_make')
    _start(t, n)
    c = _Calls(t)
    buf = t.buf(0x290)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    t.ret = None
    return []

"""tests for match/src/ship_pull.c (tools/difftest.py; match/GUIDE.md says how they are written). The pair's work (0x150 bytes, its
header before it) is built here with its sides, frame, places, angles and tables junk; the two ships are Player blobs (0x134
bytes, as ship_pair_rise's test has them) in the ships table; the flares (0xA0 bytes, state at +0x26) and the waves are junk
buffers the work points at. The wave makers (8C0C0B34, 8C0C0BE4), task_end, snd_midi_play and task_create are recorders
(_Calls): they note their arguments and return a chosen value. The rest runs as the game's."""
import random
import struct

from model import _Calls

SHIPS = 0x8C1E7E88                       # the two ships' Player pointers (ships_q)
PLAY_MODE, SCORES, PLAYER_DIR = 0x8C174E4C, 0x8C1E7D8C, 0x8C1E7E84
FLAGS_D50, PLAY_PLAYERS = 0x8C1E7D50, 0x8C174E50
TASK_CREATE, TASK_END, SND_MIDI_PLAY = 0x8C079314, 0x8C079474, 0x8C07DD44
WAVE_B34, WAVE_BE4 = 0x8C0C0B34, 0x8C0C0BE4
PULL_UPDATE, PULL_DRAW = 0x8C0C1340, 0x8C0C0964
SIGS = {}
UNREACHED = {'pull_update': 'the test for a state below 0 (8C0C1358) never holds: the state is a byte the game zero-extends'}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once, whatever the random
    numbers): counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _ship(t, colour=None, speed=None, x=None):
    """a ship's Player (0x134 bytes): flags, colour (+6), move speed (+0x3C), place (+0x60), and the angles (+0x84 to +0x8C)
    set; the header before it"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    b[6] = colour if colour is not None else t.u32(0, 1)
    struct.pack_into('<f', b, 0x3C, speed if speed is not None else t.rng.choice((0.0, 0.01, 0.5, 1.0, -0.5)))
    struct.pack_into('<3f', b, 0x60, x if x is not None else f(-30, 30), f(-40, 40), f(-2, 2))
    struct.pack_into('<3i', b, 0x84, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                     t.rng.randint(-0x8000, 0x8000))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _ships(t, colours=(None, None), speeds=(None, None), xs=(None, None)):
    """the two ships in the ships table"""
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t, colours[p], speeds[p], xs[p]))


def _flare(t, state):
    """a flare (0xA0 bytes): its state at +0x26"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xA0))
    b[0x26] = state & 0xFF
    return t.bytes(bytes(b))


def _pull(t, sides, frame, state=None, time=None):
    """the pair's work (0x150 bytes, its header before it): the state, the sides, the frame, the places, angles, the
    current places and angles, goals, velocities, time, the points on the path and the rate junk; the flares' and the
    waves' pointers are junk buffers (each flare's state set)"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x150))
    b[0] = state if state is not None else t.rng.randint(0, 4)
    b[1] = sides[0] & 0xFF
    b[2] = sides[1] & 0xFF
    struct.pack_into('<h', b, 4, frame)
    struct.pack_into('<6f', b, 8, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x20, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6f', b, 0x38, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6f', b, 0x50, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x68, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x80, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<i', b, 0x98, time if time is not None else t.rng.randint(0, 0x200))
    struct.pack_into('<6f', b, 0x9C, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<f', b, 0xB4, f(0, 0.5))
    for k in range(2):
        struct.pack_into('<I', b, 0x138 + 4 * k, _flare(t, t.rng.randint(0, 5)))
        struct.pack_into('<I', b, 0x140 + 4 * k, _flare(t, t.rng.randint(0, 5)))
        struct.pack_into('<I', b, 0x148 + 4 * k, t.buf(0x68))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _sides(n):
    """the sides for call n: each of the two ships on, off (-1) or colour 0 or 1, over the 9 combinations"""
    return ((-1, 0, 1)[n % 3], (-1, 0, 1)[(n // 3) % 3])


# -- pull_follow ------------------------------------------------------------------------------------------------
def pull_follow(t):
    n = _next('pull_follow')
    _ships(t, speeds=((0.0, 0.01, 0.5, 1.0, -0.5, 0.025)[n % 6], (0.5, 0.025, 0.0, 1.0)[n % 4]))
    k = n % 2
    w = _pull(t, _sides(n), 0)
    return [k, w]


# -- pull_fly ---------------------------------------------------------------------------------------------------
def pull_fly(t):
    n = _next('pull_fly')
    _ships(t)
    k = (n // 3) % 2
    w = _pull(t, _sides(n), 0)
    return [k, w]


# -- pull_event -------------------------------------------------------------------------------------------------
# (k, the side of ship k, the frame, ship k's colour): both frames each side takes, both colours, and no branch
PULL_EVENT_CASES = [(k, s, f, c) for k in (0, 1) for c in (0, 1) for (s, f) in ((0, 8), (0, 40), (1, 38), (1, 62), (-1, 7))]


def pull_event(t):
    """the wave is made at frame 8 (side 0) or 38 (side 1) and ended at 40 or 62, with the ship's colour 0 or 1 (its
    colour 4 for the wave when not 0); the frame 7 and an off side take no branch"""
    n = _next('pull_event')
    c = _Calls(t)
    wave_buf = t.buf(0x68)
    c.replace(WAVE_B34, 'ip-', ret=wave_buf, tag=1)
    c.replace(WAVE_BE4, 'ip-', tag=2)
    c.replace(TASK_END, 'p', tag=3)
    c.replace(SND_MIDI_PLAY, 'pi', tag=4)
    k, s, frame, colour = PULL_EVENT_CASES[n % len(PULL_EVENT_CASES)]
    colours = [1 - colour, 1 - colour]
    colours[k] = colour
    _ships(t, colours=tuple(colours))
    sides = [-1, -1]
    sides[k] = s
    w = _pull(t, sides, frame)
    return [k, w]


# -- pull_out_a -------------------------------------------------------------------------------------------------
def pull_out_a(t):
    n = _next('pull_out_a')
    _ships(t)
    k = n % 2
    w = _pull(t, _sides(n), 0)
    return [k, w]


# -- pull_out_b -------------------------------------------------------------------------------------------------
def pull_out_b(t):
    n = _next('pull_out_b')
    _ships(t)
    k = (n // 2) % 2
    w = _pull(t, _sides(n), 0)
    return [k, w]


# -- pull_start -------------------------------------------------------------------------------------------------
def pull_start(t):
    n = _next('pull_start')
    _ships(t)
    k = (n // 2) % 2
    w = _pull(t, _sides(n), 0)
    return [k, w]


# -- pull_make --------------------------------------------------------------------------------------------------
def _start(t, n):
    """the play mode, the scores, the stage flags, the direction bytes and the ships for call n"""
    mode = (3, 3, 0, 1, 2, 5, 6, 3, 4)[n % 9]
    t.poke8(PLAY_MODE, mode)
    a = t.rng.randint(0, 0xFFFF)                    # the scores: the second above the first on odd calls, else not
    t.poke32(SCORES, a)
    if n % 2:
        b = a + t.rng.randint(1, 0xFFFF)
    elif n % 4 == 0:
        b = a                                       # equal
    else:
        b = t.rng.randint(0, a)
    t.poke32(SCORES + 4, b)
    t.poke8(FLAGS_D50, t.rng.getrandbits(8))
    t.poke8(PLAY_PLAYERS, t.rng.getrandbits(8))
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t))
    for k in range(4):
        t.poke8(PLAYER_DIR + k, t.rng.getrandbits(8))


def pull_make(t):
    n = _next('pull_make')
    _start(t, n)
    c = _Calls(t)
    buf = t.buf(0x150)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    return []


# -- pull_update ------------------------------------------------------------------------------------------------
UP = dict(spread_ship_setup=0x8C0C0CA8, spread_ship_step=0x8C0C0B04, pull_follow=0x8C0C0F08, pull_fly=0x8C0C0F84,
          pull_event=0x8C0C1128, pull_out_a=0x8C0C1250, charge_create=0x8C089AC4, player_clear_input=0x8C08705C,
          njCalcPointEx=0x8C03C5E4, njPopMatrixEx=0x8C05A2DC, njPushMatrixEx=0x8C05A460, njRotateX=0x8C05A9A0,
          njRotateY=0x8C05AA34, njRotateZ=0x8C05AAD0, njTranslateEx=0x8C05D1F4)


def _up_cases():
    """(state, sides, frame, the step's answer)"""
    c = []
    sides = [(a, b) for a in (-1, 0, 1) for b in (-1, 0, 1)]
    for sd in sides:
        c += [(0, sd, 22, 0), (0, sd, 21, 0), (0, sd, 23, 1), (0, sd, 0x7FFF, 0)]
        c += [(1, sd, 5, 0), (1, sd, 5, 1), (2, sd, 5, 0), (2, sd, 5, 1), (3, sd, 5, 0), (3, sd, 5, 1), (4, sd, 5, 0)]
        c += [(5, sd, 5, 0), (0xFF, sd, -3, 1)]
    return c


UP_CASES = _up_cases()


def _up_index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(UP_CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def pull_update(t):
    state, sides, frame, ans = UP_CASES[_up_index(t, 'pull_update') % len(UP_CASES)]
    r = t.rng
    c = _Calls(t)
    for i, (name, sig) in enumerate((('spread_ship_setup', 'ip'), ('pull_follow', 'ip'), ('pull_fly', 'ip'),
                                     ('pull_event', 'ip'), ('pull_out_a', 'ip'), ('charge_create', 'i'),
                                     ('player_clear_input', 'i'), ('njPushMatrixEx', ''), ('njPopMatrixEx', ''),
                                     ('njRotateX', 'ii'), ('njRotateY', 'ii'), ('njRotateZ', 'ii'))):
        c.replace(UP[name], sig, tag=i + 1)
    c.replace(UP['spread_ship_step'], 'p', ret=ans, tag=20)
    c.replace(UP['task_end'] if 'task_end' in UP else TASK_END, 'p', tag=21)
    c.replace(UP['njTranslateEx'], 'p', tag=22, mem=((0, 3, 0, 4),))
    c.replace(UP['njCalcPointEx'], '-p', tag=23, mem=((0, 3, 0, 4),),
              put=((1, [struct.unpack('<I', struct.pack('<f', r.uniform(-12.0, 12.0)))[0] for _ in range(3)]),))
    _ships(t)
    t.poke8(PLAY_PLAYERS, r.getrandbits(8))
    w = _pull(t, sides, frame, state=state)
    return [w]


pull_update.calls = len(UP_CASES)

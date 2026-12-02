"""tests for match/src/stage3_set.c (tools/difftest.py; match/GUIDE.md says how they are written). The banks, the
draws and the fog calls are shallow (their callees noted with their arguments); the grid's cells are steered by the
camera's place and the stage's position, so every case of its models comes up; the task starters get their work
from a recorder of task_create (a pointer, or 0 on alternate calls), run deep, so the routine's test on the result is
real; the cue's and segment's updates and draws run on work made by the test, with the stage's position chosen by
the call. The cue's and the segment's updates use a table of 25 cases, one per call, so every compare is hit exactly
at its limit and one float step either side. The fog fade runs deep: its fall-through body (8C0AC3F4) is the game's
own code then."""
import struct

from common import ARENA
from model import _Calls

STAGE_POS = 0x8C1E7D64              # stage_pos (stage_state_q + 0x40)
ST_144 = 0x8C1E7E68                 # stage_state_q + 0x144: an integer the grid's row offset reads
CAM = 0x8C1E7E90                    # DAT_8c1e7e90: the camera's work pointer (x 0x20, y 0x24, z 0x28)
FOG_MODE = 0x8C175414
FOG_ON = 0x8C175418
LIGHT = 0x8C175424
STAGE = 0x8C1E7D24
_CALLS = [0]

SIGS = {
    'bank_load_ex': 'ipip>i', 'bank_free': 'i', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff',
    'njRotateX': 'pi', 'njScale': 'pfff', 'model_draw': 'ii', 'task_end': 'p', 'task_create': 'ppii>p',
    'snd_midi_play': 'pi>i', 'fog_range': 'ff', 'fog_color': 'iii', 'fog_fade_set': 'f', 'fog_fade_to': 'b24i',
    'stage3_load_bg00': 'i', 'stage3_load_bg01': 'i', 'stage3_load_bg02': 'i', 'stage3_load_obj00': 'i',
    'stage3_load_obj01': 'i', 'stage3_load_boss': 'i', 'stage3_grid_start': '', 'stage3_cue_start': '',
    'stage3_seg_start': '', 'stage3_grid_draw': 'p', 'stage3_cue_draw': 'p', 'stage3_seg_draw': 'p',
    '__l_divs': 'ii>i', 'FUN_8c0ac3f4': '',
}

# the stage's positions the cases use: before the grid's middle, in it, past it, past the cue's and the segment's
POSITIONS = [5000.0, 9000.0, 10000.0, 10500.0, 12000.0, 13900.0, 14000.0, 14100.0, 14250.0, 14300.0, 15000.0,
             18000.0, 19000.0, 19550.0, 19600.0, 19700.0]

CUE_THR = (17750.0, 18250.0, 18750.0, 19250.0)   # DAT_8c0edca4: the cue's four thresholds (the game's data)
CUE_END = 19600.0                                 # the cue's end: task_end once the stage is past it
DAT_4 = 0x8C0EDCB4      # the word after the thresholds: NaN in the game. The routine's loop is 4: it never reads it
SEG_END = 19600.0                                 # the segment's state 0 ends at this stage position


def _next():
    """which of the 25 calls this is: 0 to 24, each once in a run of 25 (the cases below are indexed by it)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _ulp(x, k):
    """the float32 k steps from x (x positive): x itself (k 0), one step below (-1) or above (+1)"""
    b = struct.unpack('<I', struct.pack('<f', x))[0]
    return struct.unpack('<f', struct.pack('<I', b + k))[0]


def _cue_cases():
    """the cue's update, 25 cases by call: (on, the stage's position, the four rates or None for random, poke the
    fifth threshold). Each threshold is hit exactly and one float step either side (the compares are >, and the
    sound's is on the first threshold, so on 0 there); the end likewise; the rates reach 1.0 exactly; the fifth
    threshold, NaN in the game and never read by the routine's loop of 4, is poked to a number in two calls, to see
    whether a fifth pass would write (it must not)"""
    cases = []
    for i, T in enumerate(CUE_THR):
        on = 0 if i == 0 else 1
        cases += [(on, _ulp(T, -1), None, False), (on, T, None, False), (on, _ulp(T, 1), None, False)]
    cases += [(1, _ulp(CUE_END, -1), None, False), (1, CUE_END, None, False), (1, _ulp(CUE_END, 1), None, False),
              (0, CUE_END, None, False)]
    cases += [(1, 19000.0, [1.0, 1.0, 1.0, 1.0], False), (1, 19000.0, [0.95, 0.5, 1.2, 0.0], False),
              (1, 19300.0, None, False), (0, 5000.0, None, False), (1, 19700.0, None, False),
              (0, 19300.0, None, True), (1, 19300.0, None, True), (0, 18000.0, None, False),
              (1, 16000.0, None, False)]
    return cases


CUE_CASES = _cue_cases()
assert len(CUE_CASES) == 25


def _seg_cases():
    """the segment's update, 25 cases by call: (state, the stage's position, its place, its speed), or None for a
    random one. The state-0 end (19600) is hit exactly and a step either side; the place wraps at 800, so the place
    plus its speed is exactly 800 (not wrapped) and then past it; the speed of state 1 stops growing at 0.25 exactly"""
    return [(0, _ulp(SEG_END, -1), 100.0, 0.0), (0, SEG_END, 100.0, 0.0), (0, _ulp(SEG_END, 1), 100.0, 0.0),
            (0, 19000.0, 100.0, 0.1), (0, 19700.0, 799.5, 0.25),
            (1, 0.0, 799.75, 0.25), (1, 0.0, 800.0, 0.0), (2, 0.0, 800.0, 0.0), (2, 0.0, 801.0, 0.0),
            (1, 0.0, _ulp(800.0, -1), 0.0),
            (1, 0.0, 100.0, _ulp(0.25, -1)), (1, 0.0, 100.0, 0.25), (1, 0.0, 100.0, 0.0), (1, 0.0, 100.0, 0.2475),
            (0, 0.0, 100.0, 0.25)] + [None] * 10


SEG_CASES = _seg_cases()
assert len(SEG_CASES) == 25

# the cue's draw: the stage's position by call, the thresholds its draw tests (the first three of CUE_THR: its
# fourth model is 0x50004 past the one before) each hit exactly and a step either side, then the positions above
CUE_DRAW_POS = [_ulp(T, k) for T in CUE_THR[:3] for k in (-1, 0, 1)] + POSITIONS
assert len(CUE_DRAW_POS) == 25


def _none(t):
    t.shallow = True
    t.ret = None
    return []


def _async(t):
    t.shallow = True
    t.ret = None
    return [t.u32(0, 1)]


def stage3_load_bg00(t):
    return _async(t)


def stage3_load_bg01(t):
    return _async(t)


def stage3_load_bg02(t):
    return _async(t)


def stage3_load_obj00(t):
    return _async(t)


def stage3_load_obj01(t):
    return _async(t)


def stage3_load_boss(t):
    return _async(t)


def stage3_load_first(t):
    return _none(t)


def stage3_free_bg00(t):
    return _none(t)


def stage3_load_late(t):
    return _none(t)


def stage3_load_bg02_boss_now(t):
    return _none(t)


def stage3_free_obj(t):
    return _none(t)


def stage3_free_bg01(t):
    return _none(t)


def _draws(t):
    """the drawing calls are recorders (they note their arguments, and keep the registers the routine keeps):
    the routine runs as the game's code otherwise, so the division it does is the game's"""
    c = _Calls(t)
    for tag, (name, sig) in enumerate((('njPushMatrixEx', ''), ('njPopMatrixEx', ''), ('njTranslate', 'pfff'),
                                       ('njRotateX', 'pi'), ('njScale', 'pfff'), ('model_draw', 'ii')), 1):
        c.replace(_a(name), sig, tag=tag)
    return c


def _cells(t, x0, z0, pos, st):
    """the camera's place that makes the grid's first cell (x0, z0), with the stage's position pos and the integer
    at +0x144 st (the row offset of the game's code). Returns the camera's (x, y, z) floats"""
    col = (x0 + 1250) // 500
    if pos <= 14250.0 and st <= 5000:
        rowq = z0 + 1250
    else:
        rowq = z0 + 1750
    row = rowq // 500
    k = t.rng.choice((0, 499, t.rng.randrange(500)))
    kz = t.rng.choice((0, 499, t.rng.randrange(500)))
    cx = col * 500 + k if col >= 0 else col * 500 - k
    cz = row * 500 + kz if row >= 0 else row * 500 - kz
    return float(cx), float(t.rng.uniform(-100, 100)), float(cz)


def stage3_grid_draw(t):
    _draws(t)
    n = _next()
    pos = POSITIONS[n % len(POSITIONS)] if n % 5 else t.rng.choice(POSITIONS)
    st = (1000, 5000, 5001, 9000)[n % 4]          # 5000 and 5001 are the limit of the row's test
    if n % 5 == 0:
        x0, z0 = -5250.0, -6750.0                    # the model 0x50003 cell
        pos = 14300.0
    elif n % 5 == 1:
        x0, z0 = -6250.0, -7750.0                    # 0x40001 at a row's second case
    elif n % 5 == 2:
        x0, z0 = -5750.0, -4750.0                    # the x -5750 and z -4750 cases, 10000 to 14000: the limits
        pos = (10000.0, 14000.0, _ulp(10000.0, 1), _ulp(14000.0, -1), _ulp(14000.0, 1))[n // 5]   # n = 2, 7, ..
    elif n % 5 == 3:
        x0, z0 = float(t.rng.randrange(-6, 7) * 500 - 250), -8250.0
    else:
        x0 = float(t.rng.randrange(-6, 7) * 500 - 250)
        z0 = float(t.rng.randrange(-8, 8) * 500 - 250)
    cam = t.buf(0x40)
    cx, cy, cz = _cells(t, int(x0), int(z0), pos, st)
    struct.pack_into('<3f', t.mem, cam - ARENA + 0x20, cx, cy, cz)
    t.poke32(CAM, cam)
    t.pokef(STAGE_POS, pos)
    t.poke32(ST_144, st)
    return [t.buf(0x40)]


def stage3_grid_update(t):
    t.shallow = True
    t.pokef(STAGE_POS, t.rng.choice((17000.0, 18000.0, 18500.0, 19000.0)))
    return [_work(t, 0)]


def _work(t, size, body=None):
    """a task's work: its 0x18-byte header (junk) before it, and the body"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(size))
    if body is not None:
        b[:len(body)] = body
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def stage3_grid_start(t):
    c = _Calls(t)
    c.replace(_a('task_create'), 'ppii>p', ret=t.buf(0x40))
    t.shallow = True
    return []


def _a(name):
    from main import _addr
    return _addr(name)


def stage3_grid_start_thunk(t):
    return stage3_grid_start(t)


def stage3_cue_draw(t):
    _draws(t)
    t.pokef(STAGE_POS, CUE_DRAW_POS[_next()])
    body = bytearray(0x24)
    struct.pack_into('<f', body, 4, t.rng.uniform(-300, 300))
    return [_work(t, 0x24, bytes(body))]


def stage3_cue_update(t):
    t.shallow = True
    on, pos, rates, poke = CUE_CASES[_next()]
    r = t.rng
    t.pokef(STAGE_POS, pos)
    if poke:
        t.pokef(DAT_4, 0.0)
    body = bytearray(0x24)
    body[0] = on
    for i in range(4):
        struct.pack_into('<f', body, 4 + 4 * i, r.uniform(-200, 200))             # rise[i]
        struct.pack_into('<f', body, 0x14 + 4 * i, rates[i] if rates else r.uniform(0, 1.2))   # rate[i]
    return [_work(t, 0x24, bytes(body))]


def stage3_cue_start(t):
    c = _Calls(t)
    n = _next()
    c.replace(_a('task_create'), 'ppii>p', ret=t.buf(0x40) if n % 2 else 0)
    return []


def stage3_cue_start_thunk(t):
    return stage3_cue_start(t)


def stage3_seg_draw(t):
    _draws(t)
    t.pokef(STAGE_POS, t.rng.choice(POSITIONS))
    body = bytearray(0xC)
    struct.pack_into('<f', body, 4, t.rng.uniform(-400, 800))
    return [_work(t, 0xC, bytes(body))]


def stage3_seg_update(t):
    t.shallow = True
    case = SEG_CASES[_next()]
    r = t.rng
    if case is None:
        state = r.choice((0, 1, 2))
        pos = r.choice(POSITIONS)
        place, speed = r.uniform(0, 800), r.uniform(0, 0.3)
    else:
        state, pos, place, speed = case
    t.pokef(STAGE_POS, pos)
    body = bytearray(0xC)
    body[0] = state
    struct.pack_into('<ff', body, 4, place, speed)
    return [_work(t, 0xC, bytes(body))]


def stage3_seg_start(t):
    c = _Calls(t)
    n = _next()
    c.replace(_a('task_create'), 'ppii>p', ret=t.buf(0x40) if n % 2 else 0)
    return []


def stage3_seg_start_thunk(t):
    return stage3_seg_start(t)


def stage3_init(t):
    t.shallow = True
    t.pokef(STAGE_POS, 0.0)
    return []


def stage3_fog_fade(t):
    return []

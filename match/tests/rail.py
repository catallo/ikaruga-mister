"""tests for match/src/rail.c (tools/difftest.py; match/GUIDE.md says how they are written). A rail's path is built
here (its points: cum, seg, x, y, the lengths worked out as rail_path_set does); the mover and the sound and beam
calls are recorders (_Calls) that note their arguments; the matrix and the game's own routines run deep."""
import struct

from model import _Calls
from common import ARENA

UNREACHED = {'rail_mover_2': 'the phase is an unsigned byte (extu.b), so its test for a negative phase (8C0AFBE6) always holds and the '
                                 'out-of-range jump below it (8C0AFBEA) never runs'}

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
AREA_PROBE = 0x8C08B1E4
AREA_ADD = 0x8C08B0A4
BOX_INIT = 0x8C08B00C
SND_STOP = 0x8C07E328
SND_PLAY = 0x8C07E1B0
SND_FADE = 0x8C07E3B4
SND_MOVE = 0x8C07E220
LBEAM = 0x8C0939E4
MODEL_DRAW = 0x8C07AB1C
PROBE_MAKE = 0x8C0AF464
POINTS = 0x8C0AF538
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njRotateZ': 'pi',
    'njRotateX': 'pi', 'njTranslate': 'ifff', 'njTranslateEx': 'p', 'njCalcPointEx': 'b12p',
    'model_draw': 'ii>i', 'area_probe': 'p>i', 'area_add': 'pp', 'box_init': 'ppi', 'snd_shot_stop': 'i',
    'snd_shot_play': 'pi>i', 'snd_shot_fade': 'ii', 'snd_shot_move': 'ip', 'lbeam_make': 'fiiiiiii',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, n, dying=0, fields=()):
    """a task's work (its 0x18-byte header before it, +1 the dying byte): n bytes of junk with the fields (offset,
    format, values) packed in; returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _path(t, n, last_y0=False):
    """a path of n points (16 bytes each: cum, seg, x, y), its lengths as rail_path_set works them out. Returns
    (address, cum list, count)"""
    xs = [t.rng.uniform(-40, 40)]
    ys = [t.rng.uniform(-40, 40)]
    for _ in range(n - 1):
        xs.append(xs[-1] + t.rng.uniform(-30, 30))
        ys.append(ys[-1] + t.rng.uniform(-30, 30))
    cum = [t.rng.uniform(0, 3)]
    seg = []
    for i in range(1, n):
        seg.append(abs(xs[i] - xs[i - 1]) + abs(ys[i] - ys[i - 1]) + 0.5)
        cum.append(cum[-1] + seg[-1])
    seg.append(t.rng.uniform(1, 9))
    if last_y0:
        ys[-1] = 0.0                                              # the last point at y 0: the place is the base's
    data = b''.join(struct.pack('<4f', cum[i], seg[i], xs[i], ys[i]) for i in range(n))
    return t.bytes(data), cum, n


def _mover_fields(t, k, cum_n):
    """the fields the mover (rail_advance, rail_update) reads: the path, its count, the distance, speed, timer"""
    edge = k % 4 in (1, 2)                                         # at the edge of the area test (50 or -50 high)
    addr, cum, n = _path(t, cum_n, last_y0=edge)
    total = cum[-1]
    dist = t.rng.choice((0.0, t.rng.uniform(0, total), t.rng.uniform(0, total * 1.2), total + 5.0))
    speed = t.rng.choice((0.0, 0.5, 3.0, t.rng.uniform(0, 25), 0.995, 0.2))
    return [(0x94, '<B', (n,)), (0xA4, '<I', (addr,)), (0xA0, '<f', (dist,)), (0x9C, '<f', (speed,)),
            (0x98, '<f', (t.rng.choice((0.0, 1.0, 4.0, 0.2)),)), (0x14, '<B', (t.rng.choice((0, 0, 1, 15)),)),
            (0x08, '<3f', (t.rng.uniform(-50, 50), t.rng.uniform(-50, 50), 0.0))]


# -- rail_probe_update ------------------------------------------------------------------------------------------
def rail_probe_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(AREA_PROBE, 'p>i', ret=k % 2)                        # area_probe: inside (1) or outside (0)
    w = _work(t, 0xDC, dying=1 if k % 5 == 4 else 0,
              fields=[(0x54, '<12f', tuple(t.rng.uniform(-30, 30) for _ in range(12)))])
    probe = t.words([w])                                           # the probe's work: the rail's address
    return [probe]


# -- rail_probe_make --------------------------------------------------------------------------------------------
def rail_probe_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(4)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    w = _work(t, 0xDC)
    return [w]


# -- rail_path_set ----------------------------------------------------------------------------------------------
def rail_path_set(t):
    t.ret = None
    w = _work(t, 0xDC)
    n = t.u32(0, 12)
    pts = b''.join(struct.pack('<4f', *(t.rng.uniform(-50, 50) for _ in range(4))) for _ in range(16))
    return [w, t.bytes(pts), n]


# -- rail_points ------------------------------------------------------------------------------------------------
def rail_points(t):
    t.ret = None
    t.shallow = True                                               # the matrix calls: noted, not run
    w = _work(t, 0xDC, fields=[(0xAC, '<3f', tuple(t.rng.uniform(-30, 30) for _ in range(3))),
                               (0xBC, '<i', (t.rng.randint(-0x8000, 0x7FFF),))])
    return [w]


# -- rail_advance -----------------------------------------------------------------------------------------------
def rail_advance(t):
    t.ret = None
    k = _next() - 1
    w = _work(t, 0xDC, fields=_mover_fields(t, k, t.rng.randint(1, 9)) if k % 7 != 6 else
              [(0x94, '<B', (1,)), (0x08, '<3f', (1.0, 2.0, 3.0))])
    return [w]


# -- rail_draw --------------------------------------------------------------------------------------------------
def rail_draw(t):
    t.ret = None
    t.shallow = True
    dist = t.rng.randint(-500, 500)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, dist & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    w = _work(t, 0xDC, fields=[(0xAC, '<3f', tuple(t.rng.uniform(-30, 30) for _ in range(3)))])
    return [w]


# -- rail_zap_update --------------------------------------------------------------------------------------------
def rail_zap_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(SND_STOP, 'i')
    c.replace(SND_PLAY, 'pi>i', ret=k % 3)
    rail = _work(t, 0xDC, dying=1 if k % 6 == 5 else 0,
                 fields=[(0x02, '<B', (t.rng.choice((0xFF, 0xFF, 2)),))])
    frames = (1, 1, 2, 0, 5, -1, 1, 3)[k % 8]
    z = _work(t, 8, fields=[(0, '<I', (rail,)), (4, '<h', (frames,))])
    return [z]


# -- rail_zap_make ----------------------------------------------------------------------------------------------
def rail_zap_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(8)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    w = _work(t, 0xDC)
    return [w, t.rng.choice((5, 1, 0, -3, 0x7FFF))]


# -- rail_update ------------------------------------------------------------------------------------------------
def rail_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=t.buf(8))                 # rail_zap_make's zap task
    c.replace(POINTS, 'p')                                         # rail_points (its own test)
    c.replace(LBEAM, 'fiiiiiii', ret=0)
    c.replace(SND_FADE, 'ii', ret=0)
    c.replace(SND_MOVE, 'ip', ret=0)
    c.replace(AREA_ADD, 'pp', ret=0)
    c.replace(TASK_END, 'p')
    step = c.recorder('p', ret=1 if k % 4 == 3 else 0)            # the mover: 1 ends the rail
    fields = _mover_fields(t, k, t.rng.randint(1, 9))
    fields += [(0xA8, '<I', (step,)),
               (0x02, '<B', (t.rng.choice((0xFF, 2)),)),
               (0x15, '<4B', tuple(t.rng.choice((0, 1, 3, 0xFF)) for _ in range(4))),
               (0x19, '<4B', tuple(t.rng.choice((0, 1, 0)) for _ in range(4))),
               (0x1D, '<4B', tuple(t.rng.choice((0, 1, 0x80, 0)) for _ in range(4))),
               (0x0C, '<f', (t.rng.choice((-60.0, -10.0, 0.0, 20.0, 49.5, 60.0)),)),
               (0xBC, '<i', (t.rng.randint(-0x8000, 0x7FFF),))]
    if k % 4 in (1, 2):                                            # its place at 50 or -50 high: 49.5 and -50.5 with the drift 0.5
        t.pokef(0x8C200DF4, 0.5)
        fields += [(0x9C, '<f', (0.0,)), (0x14, '<B', (0,)), (0xA0, "<f", (1000.0,)),
                   (0x0C, '<f', (49.5 if k % 4 == 1 else -50.5,))]
    if k % 3 == 0:                                                 # a speed that the step raises past its maximum
        fields += [(0x98, '<f', (1.0,)), (0x9C, '<f', (0.995,)), (0x14, '<B', (0,))]
    w = _work(t, 0xDC, fields=fields)
    return [w]


# -- rail_make --------------------------------------------------------------------------------------------------
def rail_make(t):
    t.ret = None
    k = _next() - 1
    work = t.buf(0xDC + 0x18) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 8 == 7 else work)
    c.replace(PROBE_MAKE, 'p')                                      # rail_probe_make (its own test)
    c.replace(POINTS, 'p')                                         # rail_points (its own test)
    b = bytearray(0x3C)
    struct.pack_into('<3f', b, 0, *(t.rng.uniform(-40, 40) for _ in range(3)))
    struct.pack_into('<3i', b, 0x0C, t.rng.randint(-99, 99), t.rng.randint(-0x8000, 0x7FFF), 7)
    b[0x38] = (k % 5)                                              # kinds 0 to 3 (and 4: none)
    return [t.bytes(bytes(b))]


# -- the movers (rail_mover_0 to _3: one per kind of rail; each phase is one step of the rail's path) -------------
DISTS = (-5.0, 0.0, 5.0, 10.0, 12.0, 30.0, 37.5, 40.0, 49.0, 51.0, 77.5, 90.0, 120.0, 140.0, 190.0, 197.5, 300.0)


def _mover(t, phase, counter, dist, model):
    """a mover's work: its phase, counter, distance and model, with junk speeds and gates"""
    return _work(t, 0xDC, fields=[
        (0x00, '<B', (phase,)), (0x04, '<H', (counter,)), (0x01, '<B', (model,)),
        (0x98, '<2f', (t.rng.uniform(0, 1), t.rng.uniform(0, 1))), (0x9C, '<f', (t.rng.uniform(0, 1),)),
        (0xA0, '<f', (dist,)), (0x15, '<4B', tuple(t.rng.getrandbits(8) for _ in range(4)))])


def _dist(t, phase, thresholds):
    """a distance for a phase: at its threshold (the test is 'past': just above, at and just below) or any"""
    if phase not in thresholds:
        return t.rng.choice(DISTS)
    x = thresholds[phase]
    return t.rng.choice((x, x, x - 1.0, x + 1.0))


def rail_mover_0(t):
    t.ret = 'r0'
    k = _next() - 1
    p = k % 6
    return [_mover(t, p, 0, _dist(t, p, {1: 10.0, 2: 50.0}), (k // 6) % 2)]


def rail_mover_1(t):
    t.ret = 'r0'
    k = _next() - 1
    p = k % 6
    return [_mover(t, p, 0, _dist(t, p, {1: 40.0, 2: 140.0}), (k // 6) % 2)]


def rail_mover_2(t):
    t.ret = 'r0'
    k = _next() - 1
    p = k % 9
    counter = t.rng.choice((250, 251, 0, 7, 400))
    return [_mover(t, p, counter, _dist(t, p, {2: 50.0, 3: 90.0, 4: 120.0, 5: 190.0}), (k // 9) % 2)]


def rail_mover_3(t):
    t.ret = 'r0'
    k = _next() - 1
    p = k % 6
    counter = t.rng.choice((13, 14, 15, 0, 400))
    return [_mover(t, p, counter, _dist(t, p, {1: 37.5, 2: 77.5, 3: 197.5}), (k // 6) % 2)]

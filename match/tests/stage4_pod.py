"""tests for match/src/stage4_pod.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

TASK_END, STAGE_BAR_SET, KILL_FX_B = 0x8C079474, 0x8C08FF98, 0x8C090568
SND_SHOT_PLAY, WISP_AIM_A, PIECE_SPAWN = 0x8C07E1B0, 0x8C091748, 0x8C08C4F4
OBJ_MODEL_DRAW_NODES, HIT_LIST_ADD, NJ_SET_MATRIX, NJ_TRANSLATE = 0x8C09014C, 0x8C08A5E4, 0x8C05AC4C, 0x8C05D18C
CAMERA = 0x8C1E7E90

SIGS = {'njSetMatrix': 'ip', 'njTranslate': 'ifff', 'hit_list_add': 'ip', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
        'obj_model_draw_nodes': 'iippp>i'}

_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case is run at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, b):
    """a task's work (its 0x18-byte header before it): the bytes b"""
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return hdr + 0x18


def _cam(t):
    """the camera's work (dist at +8): the global DAT_8c1e7e90 points at it"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<i', b, 8, t.rng.randint(-700, 700))
    return t.bytes(bytes(b))


def _nodes(t):
    """a node tree (0x180 bytes): the pointer at +0x13C is valid, as the gun's hooks write through it"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x180))
    struct.pack_into('<I', b, 0x13C, t.buf(16))
    return t.bytes(bytes(b))


def _part(t, nodes, b30=0, part31=0, table=0, motion=0):
    """a stage 4 part (0x380 bytes): its end +0x30, +0x31, its shot table index +0x28, its motion +0x2A, its
    node tree +0x38, its kill count +0x3F; junk elsewhere"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    b[0x28] = table
    b[0x2A] = motion
    b[0x30] = b30
    b[0x31] = part31
    b[0x3F] = t.rng.randint(1, 4)
    struct.pack_into('<I', b, 0x38, nodes)
    return t.bytes(bytes(b))


def _pod(t, part, nodes, index=0, hp=120, team=0x35, flip=0, timer=0, angle=0x4000, aim=None):
    """a pod's work (0x84 bytes): its place and velocity, its swing angle, its hit object (team, hp), its part, its
    node tree, its index, its swing's direction and its timer; junk elsewhere"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x84))
    struct.pack_into('<3f', b, 4, *[t.rng.uniform(-40, 40) for _ in range(3)])
    struct.pack_into('<3f', b, 0x10, *[t.rng.uniform(-2, 2) for _ in range(3)])
    struct.pack_into('<i', b, 0x20, angle)
    b[0x2A] = team
    struct.pack_into('<H', b, 0x30, hp)
    struct.pack_into('<II', b, 0x68, part, nodes)
    b[0x70] = index
    b[0x72] = flip
    struct.pack_into('<h', b, 0x74, timer)
    struct.pack_into('<3f', b, 0x78, *(aim or [t.rng.uniform(-6, 6) for _ in range(3)]))
    return _work(t, b)


# (part's end +0x30, pod's hit points, part's +0x31 (0: the pod is held at its timer), the swing's direction (flip),
#  its timer, the part's shot table index, team (0x35 odd, 0x36 even), the swing's angle): the 25 calls in turn
CASES = [
    (1, 120, 0, 0, 0, 0, 0x35, 0x4000),         # the part is ending: the pod ends
    (0, 0, 0, 0, 0, 0, 0x35, 0x4000),           # killed: its burst, the part's count
    (0, 0, 1, 1, 0, 3, 0x36, 0x2000),           # killed, the swing on: the same
    (0, 120, 0, 0, 0, 2, 0x35, 0x4000),         # held: its timer from the table, halved (flip down)
    (0, 120, 0, 1, 0, 5, 0x36, 0x4000),         # held, swinging up: the timer 0
    (0, 120, 1, 1, 0, 6, 0x35, 0x7F00),         # swings up past 0x8000: turns back, fires (odd team)
    (0, 120, 1, 0, 0, 6, 0x36, -0x7F00),        # swings down past -0x8000: turns back, fires (even team)
    (0, 120, 1, 1, 0, 0, 0x36, 0x4000),         # swings up, fires (table 0)
    (0, 120, 1, 0, 5, 1, 0x35, 0x1000),         # swings down, timer 5 counts on
    (0, 120, 1, 1, 3, 2, 0x36, 0),              # swings up, timer 3 counts on
    (0, 120, 1, 0, 0, 7, 0x35, 0x0100),         # swings down and fires (table 7: 0)
    (0, 120, 1, 1, 1, 4, 0x35, -0x4000),        # timer 1 counts on (to 0)
    (0, 120, 1, 0, 0, 3, 0x36, 0x7FF0),         # swings down, timer 0: it fires, the reload is table 3
    (0, 120, 1, 1, 0, 1, 0x35, 0x7EE0),         # up to exactly 0x8000: no turn, fires
    (0, 0, 1, 0, 0, 4, 0x36, 0x2000),          # killed while swinging: the burst
    (0, 120, 0, 0, 0, 7, 0x36, -0x4000),        # held: table 7 gives 0
    (0, 120, 0, 1, 0, 0, 0x35, -0x2000),        # held, swinging up
    (0, 120, 1, 0, 7, 5, 0x35, -0x7FF0),       # down past -0x8000 with timer 7: turns back, counts on
    (0, 120, 1, 1, 0, 2, 0x35, -0x8000),        # up from -0x8000
    (0, 120, 1, 0, 0, 0, 0x36, 0x8000),         # down from 0x8000
    (0, 120, 0, 0, 4, 3, 0x36, 0x1234),         # held, the timer on
    (0, 120, 0, 1, 2, 6, 0x35, 0x5678),         # held, up
    (0, 120, 1, 0, 0, 5, 0x35, 0x0120),        # down and fires
    (0, 0, 0, 1, 0, 7, 0x36, 0),                # killed while held
    (0, 120, 1, 0, 2, 2, 0x36, -0x1000),        # timer 2 counts on
]


def stage4_pod_init(t):
    # the matrix calls are the game's: the first start point and the second go through point_to_field
    t.ret = None
    nodes = _nodes(t)
    part = _part(t, nodes)
    return [_pod(t, part, nodes, angle=t.rng.randint(-0x8000, 0x7FFF))]


def stage4_pod_draw(t):
    t.ret = None
    t.shallow = True                # the matrix, the hit list and the model's draw are noted, not run
    t.poke32(CAMERA, _cam(t))
    k = _next() - 1
    nodes = _nodes(t)
    part = _part(t, nodes, motion=2 if k % 2 == 0 else t.rng.choice((0, 1, 3)))
    return [_pod(t, part, nodes, index=k % 2, timer=0)]


def stage4_pod_update(t):
    t.ret = None
    k = _next() - 1
    b30, hp, part31, flip, timer, table, team, angle = CASES[k]
    nodes = _nodes(t)
    part = _part(t, nodes, b30=b30, part31=part31, table=table)
    pod = _pod(t, part, nodes, hp=hp, team=team, flip=flip, timer=timer, angle=angle)
    c = _Calls(t)
    c.replace(STAGE_BAR_SET, 'p')
    c.replace(TASK_END, 'p')
    c.replace(KILL_FX_B, 'ipppfi', mem=((2, 3, 0, 4), (3, 3, 0, 4)))
    c.replace(SND_SHOT_PLAY, 'pi', 0, 0, mem=((0, 3, 0, 4),))
    c.replace(WISP_AIM_A, 'fipi', 0, 0, mem=((1, 3, 0, 4),))
    c.replace(PIECE_SPAWN, 'ippff', 0, 0, mem=((2, 3, 0, 4),))
    return [pod]

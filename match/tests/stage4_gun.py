"""tests for match/src/stage4_gun.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

TASK_CREATE, TASK_END, STAGE_BAR_SET, KILL_FX_B = 0x8C079314, 0x8C079474, 0x8C08FF98, 0x8C090568
SND_SHOT_PLAY, MOTION_STEP, AIM_TURN_TO, BOLT_AIM_B = 0x8C07E1B0, 0x8C07CC64, 0x8C094674, 0x8C0913E4
FOLLOW_CREATE, OBJ_MAKE, MODEL_NODES_OPEN = 0x8C08E598, 0x8C08A3E8, 0x8C07AC60
OBJ_MODEL_DRAW_NODES_MOTION, OBJ_MODEL_DRAW_NODES = 0x8C090178, 0x8C09014C
HIT_LIST_ADD, NJ_SET_MATRIX, NJ_TRANSLATE = 0x8C08A5E4, 0x8C05AC4C, 0x8C05D18C
CAMERA = 0x8C1E7E90
LAB_TASK_END = 0x8C0BC654
POLAR_POINT = 0x8C0796E0

SIGS = {'njSetMatrix': 'ip', 'njTranslate': 'ifff', 'hit_list_add': 'ip', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
        'obj_model_draw_nodes_motion': 'fiipppi>i', 'obj_model_draw_nodes': 'iippp>i'}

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
    """a node tree (0x180 bytes): its pointers at +0x13C and +0x164 are valid (the part's hooks write through them)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x180))
    a, c = t.buf(16), t.buf(16)
    struct.pack_into('<I', b, 0x13C, a)
    struct.pack_into('<I', b, 0x164, c)
    return t.bytes(bytes(b))


def _part(t, nodes, b30=0, mode=0, motion=0, index_draw=0):
    """a stage 4 part (0x380 bytes): its mode at +0x2F, its end +0x30, its motion +0x2A, its node tree +0x38, and the
    matrices and flags the gun touches; junk elsewhere"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    b[0x2A] = motion
    b[0x2F] = mode
    b[0x30] = b30
    b[0x31] = t.rng.choice((0, 1))
    b[0x3C] = t.rng.randint(0, 4)
    b[0x3D], b[0x3E] = index_draw & 1, index_draw >> 1
    b[0x3F] = t.rng.randint(1, 4)
    b[0x41] = t.rng.randint(0, 3)
    struct.pack_into('<I', b, 0x38, nodes)
    return t.bytes(bytes(b))


def _gun(t, part, nodes, index, hp=120, team=0x35, fired=0, count=0, timer=0, counted=0, angle=0x4000,
         motion=None, frame=0.0):
    """a gun's work (0x8C bytes): its place and velocity, its angle, its hit object (team, hp), its part, its nodes,
    its index, its counts; junk elsewhere (the place of a killed gun, its offset)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x8C))
    struct.pack_into('<3f', b, 4, *[t.rng.uniform(-40, 40) for _ in range(3)])
    struct.pack_into('<3f', b, 0x10, *[t.rng.uniform(-2, 2) for _ in range(3)])
    struct.pack_into('<i', b, 0x20, angle)
    b[0x2A] = team
    struct.pack_into('<H', b, 0x30, hp)
    struct.pack_into('<II', b, 0x68, part, nodes)
    b[0x70] = index
    b[0x71] = counted
    b[0x72] = fired
    b[0x73] = index if motion is None else motion
    struct.pack_into('<h', b, 0x74, timer)
    struct.pack_into('<f', b, 0x78, frame)
    struct.pack_into('<i', b, 0x7C, count)
    struct.pack_into('<3f', b, 0x80, *[t.rng.uniform(-6, 6) for _ in range(3)])
    return _work(t, b)


# (part's end +0x30, gun's hit points, part's mode, index, team (0x35 odd, 0x36 even), motion_step's answer, count,
#  timer, counted, angle, difficulty (DAT_8c174E18), the motion's frame): the 25 calls go through these in turn
CASES = [
    (1, 120, 1, 0, 0x35, 1, 0, 0, 0, 0x4000, 0, 0.2),       # the part is ending: the gun ends
    (0, 0, 1, 0, 0x35, 1, 5, 0, 0, 0x4000, 0, 0.2),         # killed: index 0 (odd team): its burst, its draw flag
    (0, 0, 2, 1, 0x36, 0, 5, 0, 0, 0x2000, 0, 0.7),         # killed: index 1 (even team)
    (0, 120, 0, 0, 0x35, 0, 0, 0, 0, 0x4000, 0, 0.0),       # mode 0: nothing
    (0, 120, 3, 1, 0x36, 0, 0, 0, 0, 0x4000, 0, 0.0),       # no mode of the gun's: nothing
    (0, 120, 1, 0, 0x35, 0, 3, 0, 0, 0x4000, 0, 0.1),       # mode 1, its motion has ended: nothing more
    (0, 120, 1, 1, 0x35, 1, 0, 0, 0, 0x4000, 0, 0.3),       # mode 1: counted, first fire (odd team, setting 0)
    (0, 120, 1, 0, 0x36, 1, 24, 3, 1, 0x1000, 1, 0.9),      # count at 24, not fired yet (setting 1)
    (0, 120, 1, 1, 0x36, 1, 23, 5, 0, 0xC000, 2, 0.5),      # count up to 24, a frame with no burst (setting 2)
    (0, 120, 1, 0, 0x36, 1, 10, 6, 0, 0x0010, 0, 0.25),     # a burst (even team, setting 0)
    (0, 120, 1, 1, 0x35, 1, 10, 12, 1, 0x7000, 1, 0.75),    # a burst (odd team, setting 1, index 1)
    (0, 120, 1, 0, 0x35, 1, 2, -1, 0, 0x4000, 2, 0.6),      # a negative timer: no burst, it counts on
    (0, 120, 2, 0, 0x35, 1, 0, 0, 0, 0x4000, 0, 0.0),       # mode 2: turns + (angle diff positive)
    (0, 120, 2, 1, 0x36, 0, 0, 0, 0, 0x8000, 0, 0.0),       # mode 2: angle diff 0 (turns -), its motion ended
    (0, 120, 2, 0, 0x35, 1, 0, 0, 0, 0xC000, 0, 0.0),       # mode 2: angle diff negative
    (0, 120, 2, 1, 0x36, 1, 0, 0, 0, 0x1000, 0, 0.0),       # mode 2: angle diff positive, index 1
    (0, 0, 2, 0, 0x36, 1, 0, 0, 0, 0x0800, 0, 0.0),        # killed in mode 2: its burst, index 0 (even team)
    (0, 120, 1, 0, 0x36, 1, 7, 6, 1, 0x4000, 0, 0.4),       # a burst, even team, setting 0, count 7
    (0, 120, 1, 1, 0x36, 1, 0, 18, 0, 0x8100, 2, 0.1),      # 18 is 0 mod 6: a burst (setting 2)
    (0, 120, 1, 0, 0x35, 0, 0, 0, 0, 0x8100, 2, 0.1),      # not fired: nothing
    (0, 120, 2, 0, 0x36, 0, 0, 0, 1, 0x4000, 2, 0.8),       # mode 2, not fired: turns +
    (0, 0, 0, 1, 0x35, 0, 0, 0, 0, 0x4000, 0, 0.0),         # killed in mode 0: the part's draw flag is set
    (0, 0, 1, 1, 0x35, 0, 0, 0, 0, 0x4000, 0, 0.0),         # killed in mode 1
    (0, 120, 1, 1, 0x35, 1, 1, 0, 0, 0x4000, 1, 0.3),       # a burst, odd team, index 1, setting 1
    (0, 120, 1, 0, 0x36, 1, 15, 30, 0, 0x2000, 0, 0.6),     # 30 is 0 mod 6: a burst
    (0, 120, 2, 1, 0x35, 1, 0, 0, 0, 0x6000, 2, 0.4),       # mode 2, index 1, the angle a quarter turn
]


def stage4_gun_update(t):
    t.ret = None
    k = _next() - 1
    b30, hp, mode, index, team, fired, count, timer, counted, angle, diff, frame = CASES[k]
    t.poke8(0x8C174E18, diff)
    nodes = _nodes(t)
    part = _part(t, nodes, b30=b30, mode=mode, index_draw=t.rng.randint(0, 3))
    gun = _gun(t, part, nodes, index, hp=hp, team=team, fired=t.rng.randint(0, 255), count=count, timer=timer,
               counted=counted, angle=angle, frame=t.rng.uniform(0, 2))
    c = _Calls(t)
    c.replace(STAGE_BAR_SET, 'p')
    c.replace(TASK_END, 'p')
    c.replace(KILL_FX_B, 'ipppfi', mem=((2, 3, 0, 4), (3, 3, 0, 4)))
    c.replace(SND_SHOT_PLAY, 'pi', 0, 0, mem=((0, 3, 0, 4),))
    c.replace(MOTION_STEP, 'iiipf', fired, 0, put=((3, [struct.unpack('<I', struct.pack('<f', frame))[0]]),))
    c.replace(AIM_TURN_TO, 'ipii', angle + 0x40 if fired else angle)
    c.replace(BOLT_AIM_B, 'fipi', 0, 0, mem=((1, 3, 0, 4),))
    # polar_point's vector (its place about the origin) is chosen here, the same in both runs: it is the matrix's job
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-6.0, 6.0)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fi-', put=((1, words),))
    c.replace(FOLLOW_CREATE, 'iipppi', 0, 0, mem=((3, 3, 0, 4),))
    return [gun]


def stage4_gun_draw(t):
    t.ret = None
    t.shallow = True                # the matrix, the hit list and the model's draw are noted, not run
    _cam_ptr = _cam(t)
    t.poke32(CAMERA, _cam_ptr)
    k = _next() - 1
    nodes = _nodes(t)
    part = _part(t, nodes, mode=0, motion=2 if k % 2 == 0 else t.rng.choice((0, 1, 3)), index_draw=0)
    gun = _gun(t, part, nodes, k % 2, frame=t.rng.uniform(0, 2))
    return [gun]


def stage4_gun_make(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    gun = _work(t, bytes(0x8C))
    nodes = t.buf(0x40)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else gun)
    c.replace(MODEL_NODES_OPEN, 'i>p', ret=nodes)
    c.replace(OBJ_MAKE, 'ppchhpp')
    part = t.buf(0x380)
    return [part, k % 2, k // 2 % 2]

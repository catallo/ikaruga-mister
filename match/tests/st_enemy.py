"""tests for match/src/st_enemy.c (tools/difftest.py; match/GUIDE.md says how they are written). The enemy's calls are
shallow (noted with their arguments): the kind's update is a recorder whose result the test chooses (0: alive, 1: task_end),
the task_create of the make is a recorder (0 for one call in five: no task). The work is stage_enemy.h's Enemy, with the
event's start (+0x30), the motion (+0x6B), the fx flag (+0x68), the flags (+0x69) and the event's byte 2 (+0x2A) per call."""
import struct

from model import _Calls

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
KIND0 = 0x8C095764                   # stage 1's kind 0 update: replaced by a recorder (its address is the kind's)
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'motion_step': 'iiipf>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'njCalcPointEx': 'pp',
    'obj_model_draw_motion': 'fiipi>i', 'model_draw': 'ii', 'hit_list_add': 'ip', 'stage_bar_set': 'p',
    'kill_fx': 'ippifi', 'snd_shot_play': 'pi>i', 'follow_create': 'iippb8i>p', 'bullet_create': 'ippiifff>p',
    'rand_f': '>f', 'rand16': '>i', 'part_make': 'ppipp',
    'enemy_kind0': 'p>i',
}
_CALLS = {}


def _next(name):
    """which call of this routine's test this is, counted per routine (from 1)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name]


def _work(t, start, motion, fx, ev2, mflags, done, kind=0):
    """a work as stage_enemy.h's Enemy (0x94 bytes, its task header before it, its extra data after): the event's start
    (+0x30), its byte 2 (+0x2A), the done (+0), fx (+0x68), mflags (+0x69), motion (+0x6B), kind's update (+0x8C);
    returns the work's address"""
    r = t.rng
    addr = t.bytes(bytes(0x18))
    b = bytearray(0x94)
    b[0] = done
    struct.pack_into('<3f', b, 4, r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-30, 30))
    struct.pack_into('<3f', b, 0x10, r.uniform(-3, 3), r.uniform(-1, 1), r.uniform(-1, 1))
    struct.pack_into('<3i', b, 0x1C, r.randrange(0x10000), r.randrange(0x10000), r.randrange(0x10000))
    struct.pack_into('<H', b, 0x30, start)
    b[0x2A] = ev2
    b[0x68] = fx
    b[0x69] = mflags
    b[0x6B] = motion
    struct.pack_into('<f', b, 0x6C, r.uniform(0, 5))
    struct.pack_into('<f', b, 0x70, 1.0)
    struct.pack_into('<3f', b, 0x74, r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-30, 30))
    struct.pack_into('<3f', b, 0x80, r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-30, 30))
    struct.pack_into('<I', b, 0x8C, kind)
    w = addr + 0x18
    struct.pack_into('<I', b, 0x90, w + 0x94)
    t.bytes(bytes(b) + bytes(r.getrandbits(8) for _ in range(0x20)))
    return w


# -- st_enemy_update -------------------------------------------------------------------------------------------------
def st_enemy_update(t):
    """eight cases in turn: started (killed; two bullets when motion 1), or alive with the kind ending (task_end) or not
    (motion, gun, and the follow when fx is set, by bit 1 of the event's byte 2)"""
    case = (_next('st_enemy_update') - 1) % 8
    t.shallow = True
    t.ret = None
    c = _Calls(t)
    c.replace(KIND0, 'p', ret=1 if case == 2 else 0, tag=1)
    kind = KIND0
    start = 0 if case in (0, 1, 6) else 1
    motion = 1 if case in (0, 6, 7) else 0
    fx = 1 if case in (3, 4) else 0
    ev2 = (1, 0, 3, 2)[case % 4]
    w = _work(t, start, motion, fx, ev2, t.u32(0, 1), t.u32(0, 1), kind)
    return [w]


# -- st_enemy_draw ---------------------------------------------------------------------------------------------------
def st_enemy_draw(t):
    """the camera's distance, the model's result (done or not: the hit list), and the flag bit 1 of the event's byte 2"""
    n = _next('st_enemy_draw')
    t.shallow = True
    t.ret = None
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    ev2 = (0, 2, 1, 3)[n % 4]
    w = _work(t, 0, n % 3, 0, ev2, t.u32(0, 2), 1 if n % 3 == 0 else 0)
    return [w]


# -- st_enemy_create -------------------------------------------------------------------------------------------------
def st_enemy_create(t):
    """made with extra 2 or 0x20: the task's work (for one call in five none: 0 returned, nothing set)"""
    n = _next('st_enemy_create')
    t.shallow = True
    extra = (2, 0x20)[n % 2]
    buf = t.buf(0x94 + extra)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    rec = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    t.ret = 'r0'
    return [rec, extra]

"""tests for match/src/wheel_shot.c (tools/difftest.py; match/GUIDE.md says how they are written). A shot's work (0x88 bytes,
junk as the board's is) is built here with its place, timer, phase and the wheel it flies from (a wheel's work of 0x80 bytes:
its place, turn, and the two bytes the shot's update reads). The camera's work (DAT_8c1e7e90, its distance at +8) is built for
the draw. The draw's matrix and object calls are shallow (noted, with the object's result from the run); the update's
staging, burst, sound, wisp and end are recorders (_Calls) that note their arguments. The stage's flags byte 6 is poked."""
import struct

from model import _Calls

CAMERA = 0x8C1E7E90
STAGE_FLAG_6 = 0x8C1E7D50
STAGE_BAR_SET = 0x8C08FF98
KILL_FX = 0x8C0904D0
SND_SHOT_PLAY = 0x8C07E1B0
WISP_AIM_C = 0x8C091780
TASK_END = 0x8C079474
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'ii', 'njRotateY': 'ii',
    'obj_model_draw': 'iip>i', 'hit_list_add': 'ip',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _wheel(t, dying_or_d=0, b7=0):
    """the wheel a shot flies from (0x80 bytes): its place (+0x2C, +0x30), its turn (+0x18), its bytes 7 and 0xD"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x80))
    struct.pack_into('<2f', b, 0x2C, t.rng.uniform(-20, 20), t.rng.uniform(-20, 20))
    struct.pack_into('<i', b, 0x18, t.rng.randint(-0x8000, 0x7FFF))
    b[7] = b7
    b[0xD] = dying_or_d
    return t.bytes(bytes(b))


def _shot(t, wheel, timer, phase, r, count, wait, t70, obj_2a, angle):
    """a shot's work (0x88 bytes): its place, velocity, angle, object (flags, obj_2a, timer), wheel, counts, radius, offset"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x88))
    struct.pack_into('<2f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))
    struct.pack_into('<f', b, 0xC, 0.0)
    struct.pack_into('<2f', b, 0x10, t.rng.uniform(-3, 3), t.rng.uniform(-3, 3))
    struct.pack_into('<i', b, 0x20, angle)
    struct.pack_into('<H', b, 0x28, t.rng.getrandbits(16))
    b[0x2A] = obj_2a
    struct.pack_into('<H', b, 0x30, timer)
    struct.pack_into('<I', b, 0x68, wheel)
    b[0x6C] = count
    b[0x6D] = phase
    b[0x6E] = wait
    struct.pack_into('<H', b, 0x70, t70)
    struct.pack_into('<f', b, 0x80, r)
    struct.pack_into('<i', b, 0x84, t.rng.randint(-0x4000, 0x4000))
    return t.bytes(bytes(b))


# -- wheel_shot_draw --------------------------------------------------------------------------------------------
def wheel_shot_draw(t):
    t.ret = None
    t.shallow = True
    k = _next()
    cam = bytearray(t.rng.getrandbits(8) for _ in range(0x20))
    struct.pack_into('<i', cam, 8, t.rng.randint(0, 0x3000))              # the camera's distance
    t.poke32(CAMERA, t.bytes(bytes(cam)))
    shot = _shot(t, 0, 0, 0, 0, 0, 0, 0, 0, (0x0, 0x4000, -0x800, 0x1234)[k % 4])
    return [shot]


# -- wheel_shot_place -------------------------------------------------------------------------------------------
def wheel_shot_place(t):
    t.ret = None
    k = _next()
    wheel = _wheel(t)
    shot = _shot(t, wheel, 0, 0, (0.0, 2.0, 12.5, 9.0)[k % 4], 0, 0, 0, 0, t.rng.randint(-0x8000, 0x7FFF))
    return [shot]


# -- wheel_shot_update ------------------------------------------------------------------------------------------
def wheel_shot_update(t):
    t.ret = None
    k = _next()
    for addr, sig in ((STAGE_BAR_SET, 'p'), (KILL_FX, 'ip-ifi'), (SND_SHOT_PLAY, 'pi'), (WISP_AIM_C, 'fipi'),
                      (TASK_END, 'p')):
        _Calls(t).replace(addr, sig)
    # (timer, phase, radius, wait, t70, obj_2a, the wheel's byte 13, stage flag 4): the first eleven calls take each path
    # in turn; the rest are mixed
    paths = [(0, 0, 2.0, 0, 0, 0, 0, 0), (3, 0, 2.0, 0, 0, 0, 0, 1), (3, 0, 12.6, 0, 0, 1, 0, 0),
             (3, 1, 2.0, 0, 0x81, 0, 0, 1), (3, 1, 2.0, 0, 0x81, 1, 0, 0), (3, 1, 2.0, 2, 0x90, 0, 0, 1),
             (3, 1, 2.0, 2, 5, 1, 1, 0), (3, 1, 9.0, 0, 5, 0, 1, 1), (3, 2, 7.0, 0, 0, 0, 0, 0),
             (3, 2, 9.0, 0, 0, 1, 0, 1), (3, 3, 9.0, 0, 0, 0, 0, 0)]
    if k < len(paths):
        timer, phase, r, wait, t70, obj_2a, d, flag4 = paths[k]
        count = k % 3
    else:
        timer = 0 if k % 6 == 0 else 3
        phase = (0, 0, 1, 1, 1, 2, 2, 3)[k % 8]
        r = (2.0, 12.6, 7.0, 9.0, 7.5)[k % 5]
        count, wait = k % 3, (0, 2)[(k // 3) % 2]
        t70, obj_2a = (0, 0x81, 0x90, 5)[k % 4], (k // 4) % 2
        d, flag4 = (0, 1, 0)[k % 3], (k // 2) % 2
    t.poke8(STAGE_FLAG_6, (t.rng.getrandbits(8) & ~4) | (4 if flag4 else 0))
    wheel = _wheel(t, d, t.rng.getrandbits(8))
    shot = _shot(t, wheel, timer, phase, r, count, wait, t70, obj_2a, t.rng.randint(-0x8000, 0x7FFF))
    return [shot]

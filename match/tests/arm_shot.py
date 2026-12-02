"""tests for match/src/arm_shot.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

OBJ_MAKE = 0x8C08A3E8
SIGS = {
    'task_end': 'p', 'njSin': 'i>f', 'rand_f': '>f', 'stage_bar_set': 'p',
    'kill_burst': 'fippi', 'snd_shot_play': 'pi', 'aim_turn_to': 'ipii>i', 'wisp_aim_a': 'fipi',
    'obj_make': 'ppchhpp',
}


def _work(t, flags, state=0, done=0, hp=None, t_ang=None, fall=None, start_x=None, end_x=None, step=None,
          side=None, spin=None, px=None):
    """an arm shot's work (0x94 bytes) with its task header before it, its owner's flag byte (flags) pointed to
    from +4; returns the work's address"""
    owner = t.bytes(bytes([flags]))
    b = bytearray(t.rng.randrange(256) for _ in range(0x94))
    b[0] = state
    b[1] = done
    b[2] = side if side is not None else t.u32(0, 255)
    struct.pack_into('<I', b, 4, owner)
    struct.pack_into('<3f', b, 8, px if px is not None else t.rng.uniform(-30, 30), t.rng.uniform(-40, 40),
                     t.rng.uniform(-2, 2))
    struct.pack_into('<iii', b, 0x14, t.rng.getrandbits(15), t.rng.getrandbits(16), t.rng.getrandbits(16))
    struct.pack_into('<i', b, 0x20, step if step is not None else t.u32(0, 0x40))
    struct.pack_into('<3f', b, 0x24, t.rng.uniform(-3, 3), t.rng.uniform(-3, 3), t.rng.uniform(-1, 1))
    sx = start_x if start_x is not None else t.rng.uniform(-30, 30)
    ex = end_x if end_x is not None else t.rng.uniform(-30, 30)
    struct.pack_into('<3f', b, 0x30, sx, t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x3C, ex, t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<i', b, 0x48, t_ang if t_ang is not None else t.u32(0, 0x4100))
    struct.pack_into('<i', b, 0x4C, spin if spin is not None else t.rng.choice((0x1000, 0x220, 0x200, 0x100)))
    struct.pack_into('<f', b, 0x50, fall if fall is not None else t.rng.uniform(0.0, 0.6))
    struct.pack_into('<H', b, 0x54, t.rng.getrandbits(16))
    b[0x56] = t.rng.choice((0x35, 0x36))                                # the hit object's team
    struct.pack_into('<H', b, 0x5C, hp if hp is not None else t.rng.choice((0, 5, 0xF0)))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


CASES = [0]                          # the calls so far: each run's 25 calls cycle through the 12 cases below


def arm_shot_update(t):
    t.ret = None
    t.shallow = True                 # the stage bar, the burst, the sound, the wisps and the aim: noted, not run
    k = CASES[0] % 12                # every case in any 12 calls in a row
    CASES[0] += 1
    if k == 0:
        return [_work(t, t.u32(0, 0x7F), hp=0)]                           # no hit points: blows up
    if k == 1:
        return [_work(t, 0x80)]                                           # the owner's flag: blows up
    if k == 2:
        return [_work(t, 0, state=0, t_ang=t.rng.choice((0x3FF0, 0x4000, 0x4100)))]   # the arc (or its end)
    if k == 3:
        return [_work(t, t.rng.choice((0x01, 0x41, 0x03)), state=0, t_ang=0x7000)]   # the arc's end, then state 1
    if k == 4:
        return [_work(t, t.rng.choice((0x00, 0x01)), state=1, step=t.rng.choice((0, 0x3F, 0x40)), hp=5)]
    if k == 5:
        return [_work(t, 0x40, state=1, step=0x40, hp=5)]                 # falls: state 2
    if k == 6:
        return [_work(t, t.rng.choice((0x00, 0x01)), state=2, done=0, fall=t.rng.choice((0.0, 0.49, 0.6)),
                      start_x=-5.0, end_x=t.rng.choice((-3.0, 3.0)), px=t.rng.choice((-4.0, 0.0)), hp=5)]
    if k == 11:
        return [_work(t, 0x00, state=2, done=0, fall=0.6, start_x=-5.0, end_x=3.0, px=4.0, hp=5)]   # sideways to the right
    if k == 7:
        return [_work(t, 0, state=2, done=1)]                             # the done byte ends it
    if k == 8:
        return [_work(t, t.rng.choice((0x01, 0x81)), state=t.rng.choice((0, 1, 2)), spin=t.rng.choice((0x1000, 0x210)),
                      hp=5, end_x=t.rng.choice((-2.0, 2.0)))]
    if k == 10:
        return [_work(t, 0x00, state=3, hp=5)]                             # past the three states: nothing sweeps
    return [_work(t, 0x00, state=t.rng.choice((0, 1, 2)), hp=5, spin=0x1000, end_x=-1.0)]


TASK_CREATE = 0x8C079314


def arm_shot_create(t):
    calls = _Calls(t)
    calls.replace(OBJ_MAKE, 'ppch', 0)                                     # the hit object's set-up: noted (its first 4 arguments)
    # task_create gives a work (junk, the same in both runs) or 0 (no memory): noted, as the callers' own
    work = t.bytes(bytes(t.rng.randrange(256) for _ in range(0x18 + 0x94))) + 0x18
    calls.replace(TASK_CREATE, 'ppii>p', work if t.u32(0, 3) else 0)
    t.ret = None
    flag = t.bytes(bytes([t.u32(0, 255)]))
    pos = t.floats(3, -30.0, 30.0)
    dire = t.floats(3, -30.0, 30.0)
    return [flag, pos, dire, t.u32(0, 1)]

"""tests for match/src/boss_move.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

STAGE = 0x8C1E7D24              # stage_state_q (script.h)
TASK_CREATE, TASK_END = 0x8C079314, 0x8C079474
FUN_8C098B48 = 0x8C098B48

SIGS = {
    'task_end': 'p', 'FUN_8c098b48': 'pcc', 'task_create': 'ppii>p', 'njCos': 'i>f',
    'njRotateX': 'pi', 'njTranslate': 'pfff',
}


def _boss(t, phase, height=0.0):
    """a boss's work (0xE4 bytes): its height at +0x14, its phase at +0x90"""
    b = bytearray(0xE4)
    struct.pack_into('<f', b, 0x14, height)
    struct.pack_into('<i', b, 0x90, phase)
    return t.bytes(bytes(b))


def _stage(t):
    """the stage state's values that boss_pose_init reads"""
    t.poke32(STAGE + 0x144, t.rng.randint(-100000, 100000) & 0xFFFFFFFF)
    t.poke32(STAGE + 0x14C, t.rng.randint(-100000, 100000) & 0xFFFFFFFF)
    t.poke32(STAGE + 0x150, t.rng.randint(-100000, 100000) & 0xFFFFFFFF)
    t.pokef(STAGE + 0x158, t.rng.uniform(-10.0, 30.0))


def boss_path_point(t):
    """t in each of the path's parts: under 43, 43 to 83.5, past 83.5 and under 43 on, past 43 on"""
    t.ret = None
    lo, hi = t.rng.choice(((0.0, 0.25), (0.26, 0.49), (0.51, 0.75), (0.76, 1.0), (1.01, 1.3),
                           (0.257485032081604, 0.257485032081604), (0.5, 0.5)))
    return [t.f(lo, hi), t.buf(12)]


def boss_swing_rot(t):
    t.ret = None
    t.shallow = True                # njRotateX's angle is noted (and njCos is stubbed: the angle comes from its stub)
    return [_boss(t, t.rng.choice((0, 0x3FFF, 0x4000, 0x7000, 0x8000, 0xFFFF, t.u32(0, 0xFFFF))))]


def boss_swing_move(t):
    t.ret = None
    t.shallow = True                # njTranslate and njRotateX are noted with their arguments
    return [_boss(t, t.rng.choice((0, 0x3FFF, 0x4000, 0x7FFF, 0x8000, 0xC000, t.u32(0, 0xFFFF))))]


def boss_pose_init(t):
    t.ret = None
    _stage(t)
    return [t.buf(0xE4)]


def boss_pose_timer_update(t):
    """FUN_8c098b48 and task_end are recorders (the next part's routine runs the stage's own hardware)"""
    t.ret = None
    c = _Calls(t)
    c.replace(FUN_8C098B48, 'pcc', tag=2)
    c.replace(TASK_END, 'p', tag=3)
    boss = _boss(t, 0, height=t.rng.uniform(-10.0, 30.0))
    h = bytearray(0x18)
    b = bytearray(12)
    struct.pack_into('<I', b, 0, boss)
    b[4] = t.u32(0, 255)
    struct.pack_into('<f', b, 8, t.rng.uniform(-10.0, 30.0))
    return [t.bytes(bytes(h) + bytes(b)) + 0x18]


def boss_pose_timer_make(t):
    """task_create is a recorder: it notes its size and list (not its update routine's address, which is laid
    differently in ours) and returns a block of junk, or 0 (no work: the timer is not made)"""
    t.ret = None
    c = _Calls(t)
    junk = bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0xC))
    c.replace(TASK_CREATE, '--ii>p', ret=t.rng.choice((0, t.bytes(junk) + 0x18)), tag=1)
    boss = _boss(t, 0)
    return [boss, t.u32(0, 255), t.f(-10.0, 30.0)]

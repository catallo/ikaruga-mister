"""tests for match/src/spoke.c (tools/difftest.py; match/GUIDE.md says how they are written). The spoke parts' work
(a SpokePart, its extra, the controller) is built here; the controller's callees (task_create, task_end, the aim, pod_spawn,
part_b_make) are recorders (_Calls) that note their arguments and return what the case needs. The matrix, polar_point and
njSin run deep (game code, no hardware)."""
import struct

from model import _Calls
from common import ARENA

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
AIM = 0x8C094524
POD = 0x8C094DD4
PART_B_MAKE = 0x8C09419C
SHIPS = 0x8C1E7E88
NJ_PUSH = 0x8C05A460
NJ_POP = 0x8C05A2DC
NJ_UNIT = 0x8C05D20C
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'aim_player_index': 'p>i', 'pod_spawn': 'p',
        'part_b_make': 'pi>p', 'polar_point': 'fip', 'njSin': 'i>f', 'njUnitMatrix': 'i',
        'njPushMatrixEx': '', 'njPopMatrixEx': ''}
_N = [0]


def _k():
    """which of the 25 calls this is (0 to 24)"""
    k = _N[0] % 25
    _N[0] += 1
    return k


def _ctl(t, left=0, mode=0, count=0, timer=0, sub=0, dying=0):
    """a controller's work (its 0x18-byte header before it, dying at +1), its fields set and the rest junk; returns the
    work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x48))
    struct.pack_into('<BBBBhh', b, 0, left, mode, count, 0, timer, sub)
    t.bytes(bytes(b))
    return addr + 0x18


def _player(t, dying_v):
    """a ship's work with its +0x60 float: dying_v"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x64))
    struct.pack_into('<f', b, 0x60, dying_v)
    return t.bytes(bytes(b))


def _extra(t, ctl=0, fields=None):
    """a spoke's extra (0x48 bytes): its fields as given (offset: (format, value)), the rest junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x48))
    struct.pack_into('<I', b, 0x44, ctl)
    for off, (fmt, v) in (fields or {}).items():
        struct.pack_into(fmt, b, off, v)
    return t.bytes(bytes(b))


def _part(t, extra, culled=0):
    """a family B part (0x7C bytes): its culled byte, its extra at +0x78; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    b[0] = culled
    struct.pack_into('<I', b, 0x78, extra)
    return t.bytes(bytes(b))


def _f(t, lo, hi):
    return t.rng.uniform(lo, hi)


# -- spoke_part_dying -------------------------------------------------------------------------------------------
def spoke_part_dying(t):
    t.ret = None
    k = _k()
    ctl = _ctl(t, left=t.rng.randint(1, 24)) if k % 3 != 2 else 0
    ex = _extra(t, ctl=ctl)
    return [_part(t, ex)]


# -- spoke_ctl_make ---------------------------------------------------------------------------------------------
def spoke_ctl_make(t):
    t.ret = 'r0'
    k = _k()
    arm = t.buf(0x48)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    return [t.u32(0, 0xFF), t.u32(0, 0xFFFF)]


# -- spoke_ctl_update -------------------------------------------------------------------------------------------
def spoke_ctl_update(t):
    t.ret = None
    k = _k()
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(POD, 'p')
    s0, s1 = _player(t, -1.0), _player(t, 0.0 if k == 9 else 2.0)     # k 9: the ship at exactly 0
    t.poke32(SHIPS, s0)
    t.poke32(SHIPS + 4, s1)
    c.replace(AIM, 'p>i', ret=k % 2)
    case = k % 8
    if case == 0:                                   # the timer is below 0: ends
        w = _ctl(t, mode=0, timer=-1)
    elif case in (1, 2):                            # no part left, the timer over 0x78: aims, turns the record
        w = _ctl(t, left=0, mode=0, timer=0x80)
    elif case == 3:                                 # parts left: no aim, the timer counts down
        w = _ctl(t, left=3, mode=0, timer=0x80)
    elif case == 4:                                 # mode 1: the sub-timer 0x13 goes on
        w = _ctl(t, mode=1, sub=0x13, count=0, timer=0x30)
    elif case == 5:                                 # mode 1: a pod at sub 0x14, the first of three
        w = _ctl(t, mode=1, sub=0x14, count=0, timer=0x30)
    elif case == 6:                                 # mode 1: the third pod: mode 2
        w = _ctl(t, mode=1, sub=0x14, count=2, timer=0x30)
    else:                                           # mode 2: ends under 0x78, else turns
        w = _ctl(t, mode=2, sub=5, count=3, timer=0x50 if k < 12 else 0x90)
    if k == 23:                                     # a mode no game code sets (the byte's other values): not 0, 1 or 2
        w = _ctl(t, mode=3, timer=0x30)
    if case == 3 and k == 11:
        w = _ctl(t, left=0, mode=0, timer=0x70)     # no part left, but the timer is not over 0x78: no aim
    return [w]


# -- spoke_track ------------------------------------------------------------------------------------------------
def spoke_track(t):
    t.ret = None
    ex = _extra(t, ctl=0, fields={
        0x04: ('<i', t.rng.randint(-0x8000, 0x8000)),
        0x10: ('<i', t.rng.randint(0, 0xFFFF)),
        0x14: ('<i', t.rng.randint(0, 0xFFFF)),
        0x1C: ('<f', _f(t, 0, 40)), 0x20: ('<f', _f(t, 0, 10)),
        0x24: ('<f', _f(t, -50, 50)), 0x28: ('<f', _f(t, -50, 50)), 0x2C: ('<f', _f(t, -50, 50)),
        0x30: ('<f', _f(t, 0, 10)),
    })
    c = _Calls(t)
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    c.replace(NJ_UNIT, 'i')
    return [_part(t, ex)]


# -- spoke_step -------------------------------------------------------------------------------------------------
def spoke_step(t):
    t.ret = 'r0'
    k = _k()
    ctl = _ctl(t, left=5, dying=1 if k in (4,) else 0)
    case = k % 8
    state, y, ease, culled = {
        0: (0, 40.0, 0, 0), 1: (0, 20.0, 0, 0), 2: (0, 20.0, 0x3F80, 0), 3: (0, 1.0, 0, 0),
        4: (1, 0.0, 0, 0), 5: (1, 0.0, 0, 0), 6: (2, 0.0, 0, 0), 7: (2, 0.0, 0, 1),
    }[case]
    if k == 9:                                      # exactly the height 37.5
        y = 37.5
    if k == 10:                                     # exactly 1.25, and the ease at 0x3F7F (0x3FFF after its step: under 0x4000)
        y, ease = 1.25, 0x3F7F
    ex = _extra(t, ctl=ctl, fields={
        0x04: ('<i', ease), 0x08: ('<f', _f(t, 0, 2)), 0x0C: ('<f', _f(t, 0, 3)),
        0x10: ('<i', t.rng.randint(0, 0xFFFF)), 0x14: ('<i', t.rng.randint(0, 0xFFFF)),
        0x18: ('<i', t.rng.choice((-0x200, 0x100))),
        0x1C: ('<f', _f(t, 0, 30)), 0x20: ('<f', _f(t, 0, 10)), 0x28: ('<f', y), 0x2C: ('<f', _f(t, 0, 20)),
        0x30: ('<f', _f(t, 0, 10)), 0x34: ('<f', _f(t, 0, 20)),
    })
    if k == 23:                                     # a state no game code sets (the byte's other values)
        state = 3
    c = _Calls(t)
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    c.replace(NJ_UNIT, 'i')
    p = _part(t, ex, culled=culled)
    struct.pack_into('<B', t.mem, p - ARENA + 0x68, state)
    return [p]


# -- spoke_make -------------------------------------------------------------------------------------------------
def _seq_recorder(c, sig, table, cnt, mem=()):
    """a recorder like model.py's _Calls.recorder, whose return value is the next word of table: the counter at cnt
    (in memory) counts the calls. The arguments are noted as sig gives them; mem as in _Calls."""
    code = [('lit', 1, c.cell), 0x6012, 0xE200, 0x2022, 0x7004]
    for ni, _ in enumerate(sig.split('>')[0]):
        code += [0x6203 | (4 + ni) << 4, 0x2022, 0x7004]      # mov r4+ni,r2; mov.l r2,@r0; add #4,r0
    for arg, words, off, step in mem:
        code += [0x6303 | (4 + arg) << 4]
        if off:
            code += [0x7300 | off]
        for _ in range(words):
            code += [0x6232, 0x2022, 0x7004, 0x7300 | step]
    code += [0x2102,                                          # the log's end
             ('lit', 1, cnt), 0x6212, 0x6023, 0x4008,         # r1: the counter; r2: its value; r0: 4 times it
             ('lit', 3, table), 0x003E, 0x7201, 0x2122,       # r0: table[counter]; counter + 1
             0x000B, 0x0009]                                  # rts; nop
    if len(code) % 2:
        code.append(0x0009)
    lits, out = [], []
    for i, x in enumerate(code):
        if isinstance(x, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(x[2])
            x = 0xD000 | x[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(x)
    return c.t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))


def _jump_to(c, addr, rec):
    """the routine at addr becomes a jump to the recorder rec (as _Calls.replace)"""
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        c.t.poke8(addr + i, x)


def spoke_make(t):
    t.ret = None
    k = _k()
    ctl = _ctl(t, left=24, timer=0x4B0)
    parts = [_part(t, _extra(t)) for _ in range(24)]
    # part_b_make gives the 24 parts in turn, each its own (one of them 0 now and then): each row's values are kept
    table = t.words([0 if (k % 5 == 4 and i == 4 + k % 3) else p for i, p in enumerate(parts)])
    cnt = t.words([0])
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else ctl)
    _jump_to(c, PART_B_MAKE, _seq_recorder(c, 'pi>p', table, cnt, mem=((0, 1, 56, 4), (0, 4, 0, 4))))
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    c.replace(NJ_UNIT, 'i')
    spec = t.words([t.rng.randint(0, 0xFFFFFFFF) for _ in range(16)])
    return [spec]


# -- the arm (spoke_arm_draw, spoke_arm_make, spoke_arm_state, spoke_arm_spec_make) ------------------------------
NJ_TRANSLATE, NJ_TRANSLATE_EX = 0x8C05D18C, 0x8C05D1F4
NJ_ROT_X, NJ_ROT_Y, NJ_ROT_Z = 0x8C05A9A0, 0x8C05AA34, 0x8C05AAD0
NJ_GET_MATRIX = 0x8C05777C
OBJ_DRAW_MOTION, HIT_LIST_ADD, SPRITE_Z = 0x8C090118, 0x8C08A5E4, 0x8C07B2C8
PART_MAKE = 0x8C093C3C
CAM = 0x8C1E7E90
ARM_ROOM = 0x13C


def _arm(t, fields, n=0x148):
    """an arm's work (its 0x18-byte header before it), its place, speed and angles set and the rest junk, then the
    fields [(offset, format, value)]; returns the work's address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    f = t.rng.uniform
    struct.pack_into('<3f', b, 4, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<3f', b, 0x10, f(-3, 3), f(-3, 3), f(-1, 1))
    struct.pack_into('<3i', b, 0x1C, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                     t.rng.randint(-0x8000, 0x8000))
    for off, fmt, v in fields:
        struct.pack_into(fmt, b, off, v)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def spoke_arm_draw(t):
    k = _k()
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    c = _Calls(t)
    c.replace(NJ_PUSH, '', tag=1)
    c.replace(NJ_POP, '', tag=2)
    c.replace(NJ_TRANSLATE, 'ifff', tag=3)
    c.replace(NJ_TRANSLATE_EX, '-', tag=4, mem=[(0, 3, 0, 4)])   # its vector on the stack: its words noted
    c.replace(NJ_ROT_X, 'ii', tag=5)
    c.replace(NJ_ROT_Y, 'ii', tag=6)
    c.replace(NJ_ROT_Z, 'ii', tag=7)
    c.replace(NJ_GET_MATRIX, 'p', tag=8, put=((0, [t.rng.getrandbits(32) for _ in range(16)]),))
    c.replace(OBJ_DRAW_MOTION, 'fiipi', ret=k & 1, tag=9)          # culled (0) or not: the hit list
    c.replace(HIT_LIST_ADD, 'ip', tag=10)
    c.replace(SPRITE_Z, 'fii-i', tag=11, mem=[(2, 2, 0, 4)])     # its size on the stack: its words noted
    t.ret = None
    # the flashes: sizes above 0 or not (k bits 1, 2), the team's bit (k bit 3): all sixteen cases in 25 calls
    w = _arm(t, [(0x2A, '<B', (k >> 3) & 1), (0x6A, '<B', t.u32(0, 3)), (0x70, '<f', t.rng.uniform(0, 60)),
                 (0xA8, '<B', t.u32(0, 255)), (0xA9, '<B', t.u32(0, 255)),
                 (0xAC, '<f', 2.0 if (k >> 1) & 1 else (0.0 if (k >> 4) & 1 else -1.0)),
                 (0xB0, '<f', 3.0 if (k >> 2) & 1 else 0.0)])
    return [w]


def spoke_arm_make(t):
    k = _k()
    room = 8 if k % 2 == 0 else t.u32(0, 16)
    work = t.buf(ARM_ROOM + room)
    spec = t.buf(0x40)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else work)
    c.replace(PART_MAKE, 'ppipp', tag=2, mem=[(1, 16, 0, 4)])
    t.ret = 'r0'
    return [spec, room]


# the arm's state routine: (state, side, pos x, pos y, vel x, vel y, step, culled) per call, in turn (k % 25)
ARM_STATE_CASES = [
    (0, 1, 0, -20, 0.3, 0.2, 0.1, 0),          # 0: under -15: unk_74 1, state 1
    (0, 1, 0, -5, 0.3, 0.2, 0.1, 0),           # 1: not yet: stays
    (1, 1, 0, -5, 0.3, 0.5, 0.1, 1),           # 2: y speed to 0.5125, not over 0.7
    (1, 1, 0, -5, 0.3, 0.69, 0.1, 0),          # 3: over 0.7: state 2
    (2, 1, 20, 0, 0.1, 0.5, 0.1, 0),           # 4: side not 0, x past 17.5: speeds 0, state 3
    (2, 1, 0, 0, 0.1, 0.5, 0.1, 0),            # 5: x speed up by the step (0.2), y speed down 0.005
    (2, 1, 0, 0, 0.2, 0.01, 0.2, 0),           # 6: up past 0.25: capped
    (2, 1, 0, 0, 0.3, 0.01, 0.2, 0),           # 7: at 0.25 or over: not raised
    (2, 0, -20, 0, -0.1, 0.5, 0.1, 0),         # 8: side 0, x under -17.5: speeds 0, state 3
    (2, 0, 0, 0, -0.1, 0.5, 0.1, 0),           # 9: side 0, x speed down, not past -0.25
    (2, 0, 0, 0, -0.2, 0.01, 0.2, 0),          # 10: side 0: capped at -0.25
    (2, 0, 0, 0, -0.3, 0.01, 0.2, 0),          # 11: side 0: not lowered
    (3, 0, 0, 0, 0.1, -0.5, 0.0, 0),           # 12: state 3, y speed to -0.525, not culled: goes on
    (3, 0, 0, 0, 0.1, -0.9, 0.0, 1),           # 13: y speed under -0.75 stays, culled: ends
    (3, 0, 0, 0, 0.1, -0.5, 0.0, 1),           # 14: culled: ends
    (3, 0, 0, 0, 0.1, -0.9, 0.0, 0),           # 15: not culled, y speed under -0.75
    (4, 0, 0, 0, 0.1, 0.1, 0.0, 0),            # 16: a state no game code sets: only moves
    (255, 0, 0, 0, 0.1, 0.1, 0.0, 1),          # 17: the same, culled: still only moves
    (0, 1, 0, -15.0, 0.3, 0.2, 0.1, 0),        # 18: exactly -15: not under it, stays
    (1, 1, 0, -5, 0.3, 0.6875, 0.1, 0),        # 19: y speed 0.6875 + 0.0125 is exactly 0.7: not over it, stays
    (2, 0, 0, 0, -0.25, 0.01, -0.2, 0),        # 20: side 0, x speed exactly -0.25: not lowered
    (2, 1, 0, 0, 0.25, 0.01, -0.2, 0),         # 21: side not 0, x speed exactly 0.25: not raised
    (2, 1, 17.5, 0, 0.1, 0.5, 0.1, 0),         # 22: x exactly 17.5: not past it, goes on
    (2, 0, -17.5, 0, -0.1, 0.5, 0.1, 0),       # 23: side 0, x exactly -17.5: goes on
    (2, 1, 0, 0, 0.3, 0.025, 0.2, 0),          # 24: y speed exactly 0.025: not lowered
]


def spoke_arm_state(t):
    k = _k()
    state, side, px, py, vx, vy, step, culled = ARM_STATE_CASES[k % len(ARM_STATE_CASES)]
    fields = [(0, 'B', culled), (0x68, 'B', state), (0x74, 'B', t.u32(0, 1)),
              (4, '<f', px), (8, '<f', py), (0x10, '<f', vx), (0x14, '<f', vy),
              (0x13C, 'B', side), (0x140, '<f', step)]
    w = _arm(t, fields, n=0x148)
    struct.pack_into('<I', t.mem, w - ARENA + 0x138, w + 0x13C)   # its extra: the room past the work
    t.ret = 'r0'
    return [w]


def spoke_arm_spec_make(t):
    k = _k()
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<f', spec, 0x18, t.rng.uniform(-5, 5))
    struct.pack_into('<f', spec, 0x1C, t.rng.uniform(-2, 2))
    spec[0x39] = t.u32(0, 2)
    work = t.buf(ARM_ROOM + 8)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else work)
    c.replace(PART_MAKE, 'ppipp', tag=2, mem=[(1, 16, 0, 4)])
    t.ret = 'r0'
    return [t.bytes(bytes(spec))]


# -- the arm's update (spoke_arm_update) -------------------------------------------------------------------------
STAGE_BAR_SET, KILL_FX_B, SND_SHOT_PLAY, NJ_CALC_POINT = 0x8C08FF98, 0x8C090568, 0x8C07E1B0, 0x8C03C5E4
MOTION_STEP, BOLT_AIM_C, FOLLOW_CREATE, SPIN_CREATE = 0x8C07CC64, 0x8C09140C, 0x8C08E598, 0x8C08D804
SEEKER_A, PIECE_CREATE, FRAME_RUN, STEP_FN = 0x8C0920F0, 0x8C08C404, 0x8C174E04, 0x8C0B2EA8
BANKS = 0x8C1E3C44

# one call each (the update has one entry and many ways through: the motions and the flash spins): hp, the step's answer,
# unk_74, motion, unk_6b, unk_75, left, (6c, 6d, 6e, 6f), frame, team, g_frame_run, (sprite a, sprite b)
_Z4 = (0, 0, 0, 0)
ARM_UPDATE_CASES = [
    dict(hp=0),                                                                          # 0: no hit points: bursts, ends
    dict(step=1),                                                                        # 1: the step ends it
    dict(u74=0, motion=0),                                                               # 2: nothing to do
    dict(u74=0, motion=2, team=0),                                                       # 3: motion 2 back to 1
    dict(u74=0, motion=4, team=1),                                                       # 4: motion 4 back to 3
    dict(u74=0, motion=1, u6b=1),                                                        # 5: motion 1 done: to 0
    dict(u74=0, motion=3, u6b=0),                                                        # 6: motion 3 not done
    dict(u74=1, motion=2, u75=4, team=0),                                                # 7: bolt and follow, first point
    dict(u74=1, motion=2, u75=2, team=1),                                                # 8: second point, the other team
    dict(u74=1, motion=2, u75=5),                                                        # 9: odd: counts only
    dict(u74=1, motion=1, u6b=1),                                                        # 10: motion 1 done: to 2
    dict(u74=1, motion=1, u6b=0),                                                        # 11: not done
    dict(u74=1, motion=0),                                                               # 12: starts motion 1
    dict(u74=1, motion=3),                                                               # 13: (else) starts motion 1
    dict(u74=2, motion=3, frame=20.0, run=0, u6b=0, c=(0, 0, 0, 0)),                     # 14: frame 20: only the second flash
    dict(u74=2, motion=3, frame=40.0, run=0, u6b=1, c=(0, 0, 0, 0)),                     # 15: both, motion 3 done: to 4
    dict(u74=2, motion=0, run=0),                                                        # 16: starts motion 3
    dict(u74=2, motion=4, left=0, run=0),                                                # 17: nothing left
    dict(u74=2, motion=4, left=3, u75=0x20, team=0, run=0),                              # 18: a seeker and piece at the first
    dict(u74=2, motion=4, left=3, u75=0x00, team=1, run=0),                              # 19: and the second
    dict(u74=2, motion=4, left=3, u75=5, run=0),                                         # 20: no fire
    dict(u74=2, motion=5, run=0),                                                        # 21: no such motion
    dict(u74=2, motion=3, run=1, left=1, c=(1, 1, 0, 0), team=2, sa=250, sb=100, frame=16.0),  # 22: both flash spins, team bit 1
    dict(u74=2, motion=5, run=1, left=1, c=(1, 0, 1, 0), sa=1, sb=2),                    # 23: first held by its stop byte
    dict(u74=2, motion=5, run=1, left=5, c=(0, 1, 1, 1), sb=240),                        # 24: stop bytes cleared, second spins
    dict(u74=2, motion=5, run=1, left=1, c=(1, 1, 0, 1), sa=255, sb=255),                # 25: second held; sprite at 255
    dict(u74=2, motion=5, run=1, left=2, c=(1, 1, 0, 0), sa=240, sb=254),                # 26: both again, sprites near the top
    dict(u74=2, motion=5, run=1, left=1, c=(0, 0, 0, 0)),                                # 27: no flash called for
    dict(u74=2, motion=5, run=1, left=1, c=(0, 1, 0, 0), sb=3),                          # 28: only the second
    dict(u74=3, motion=2),                                                               # 29: a state no game code sets
    dict(u74=2, motion=3, run=0, frame=32.0, u6b=0, c=(0, 0, 0, 0)),                     # 30: frame exactly 32 (and 16)
    dict(u74=2, motion=3, run=0, frame=15.5, u6b=0, c=(0, 0, 0, 0)),                     # 31: frame under 16
    dict(u74=2, motion=3, run=0, frame=16.0, u6b=0, c=(0, 0, 0, 0)),                     # 32: frame exactly 16
]


_UN = [0]


def spoke_arm_update(t):
    k = _UN[0]                      # one call per case (more than 25: _k wraps at 25)
    _UN[0] += 1
    cs = ARM_UPDATE_CASES[k % len(ARM_UPDATE_CASES)]
    d = dict(hp=t.u32(1, 0xFFFF), step=0, u74=0, motion=0, u6b=0, u75=0, left=0, c=_Z4, frame=0.0,
             team=t.u32(0, 255), run=1, sa=t.u32(0, 255), sb=t.u32(0, 255))
    d.update(cs)
    # bank 2, model 0: motions 0 to 4 of 20 to 200 frames (motion_last)
    ms = [t.words([t.rng.getrandbits(32), t.rng.randint(20, 200), t.rng.getrandbits(32)]) for _ in range(5)]
    t.poke32(BANKS + 0x40 * 2 + 0x28, t.bytes(struct.pack('<5I', 0, 0, 0, 0, t.words(ms))))
    t.poke32(FRAME_RUN, d['run'])
    w = _arm(t, [(0x30, '<H', d['hp']), (0x2A, 'B', d['team']), (0x68, 'B', 0), (0x69, 'B', t.u32(0, 255)),
                 (0x6A, 'B', d['motion']), (0x6B, 'B', d['u6b']), (0x6C, 'B', d['c'][0]), (0x6D, 'B', d['c'][1]), (0x6E, 'B', d['c'][2]),
                 (0x6F, 'B', d['c'][3]),
                 (0x70, '<f', d['frame']), (0x74, 'B', d['u74']), (0x75, 'B', d['u75']), (0x76, 'B', d['left']),
                 (0xA8, 'B', d['sa']), (0xA9, 'B', d['sb']), (0xAC, '<f', t.rng.uniform(0, 2)),
                 (0xB0, '<f', t.rng.uniform(0, 2)), (0x134, '<I', STEP_FN)], n=0x148)
    c = _Calls(t)
    r = c.replace
    words = [t.rng.getrandbits(32) for _ in range(3)]
    r(STAGE_BAR_SET, 'p', tag=1)
    r(KILL_FX_B, 'ipppfi', tag=2, mem=((2, 3, 0, 4), (3, 3, 0, 4)))
    r(SND_SHOT_PLAY, 'pi>i', tag=3, mem=((0, 3, 0, 4),))
    r(TASK_END, 'p', tag=4)
    r(STEP_FN, 'p>i', ret=d['step'], tag=5)
    r(NJ_PUSH, '', tag=6)
    r(NJ_POP, '', tag=7)
    r(NJ_TRANSLATE_EX, 'p', tag=8, mem=((0, 3, 0, 4),))
    r(NJ_TRANSLATE, 'ifff', tag=9)
    r(NJ_ROT_Z, 'ii', tag=10)
    r(NJ_CALC_POINT, 'b12p', tag=11, put=((1, words),))
    r(MOTION_STEP, 'iiipf>i', ret=t.u32(0, 1), tag=12)
    r(BOLT_AIM_C, 'fipi', tag=13, mem=((1, 3, 0, 4),))
    r(FOLLOW_CREATE, 'iippb8i>p', tag=14, mem=((3, 3, 0, 4),))
    r(SPIN_CREATE, 'ifffpppii>p', tag=15, mem=((3, 16, 0, 4),))
    r(SEEKER_A, 'fipi', tag=16, mem=((1, 3, 0, 4),))
    r(PIECE_CREATE, 'fippb8i', tag=17, mem=((2, 3, 0, 4),))
    t.ret = None
    return [w]


spoke_arm_update.calls = len(ARM_UPDATE_CASES)

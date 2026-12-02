"""tests for match/src/pulse_arm.c (tools/difftest.py; match/GUIDE.md says how they are written). An arm's work (0x13C
bytes, its task header before it) and its extra (the room past it, at +0x138) are built here with their state, sizes and
matrices. The make's task and part are recorders; the draw's calls into the hardware are shallow (noted); the step runs
for real (its njCos and njSin are the game's)."""
import random
import struct

from model import _Calls
from common import ARENA

TASK_CREATE = 0x8C079314
PART_MAKE = 0x8C093C3C
G_CAMERA = 0x8C1E7E90
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njTranslateEx': 'p', 'njRotateX': 'pi',
    'njRotateY': 'pi', 'njRotateZ': 'pi', 'njGetMatrix': 'p', 'obj_model_draw_motion': 'fiipi>i', 'hit_list_add': 'ip',
    'sprite_draw_here_z': 'fiipi', 'rand_f': '>f', 'task_create': 'ppii>p', 'task_end': 'p',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _cam(t):
    """the camera: its int at +8 is the depth it is drawn from"""
    cam = t.bytes(bytes(0x20))
    t.poke32(G_CAMERA, cam)
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)


def _extra(t, side=0, timer=0, step=0.0, angle=0, amp=0.0, z=0.0):
    """an arm's extra (0x18 bytes, the room past its work): returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
    b[0] = side
    struct.pack_into('<h', b, 4, timer)
    struct.pack_into('<f', b, 8, step)
    struct.pack_into('<i', b, 0x0C, angle)
    struct.pack_into('<f', b, 0x10, amp)
    struct.pack_into('<f', b, 0x14, z)
    return t.bytes(bytes(b))


def _arm(t, extra, state=0, dead=0, hold=0, team=0, sizes=(0.0, 0.0), pos=(0.0, 0.0, 0.0), vel=(0.0, 0.0, 0.0),
         unk76=0, rot=(0, 0), motion=0, frame=0.0):
    """an arm's work (0x13C bytes, its task header before it), with its extra at +0x138; returns the arm's address"""
    hdr = bytearray(0x18)
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x13C))
    b[0] = dead
    struct.pack_into('<3f', b, 0x04, *pos)
    struct.pack_into('<3f', b, 0x10, *vel)
    struct.pack_into('<ii', b, 0x20, *rot)
    b[0x2A] = team
    b[0x68] = state
    b[0x69] = 1
    b[0x6A] = motion
    struct.pack_into('<f', b, 0x70, frame)
    b[0x74] = hold
    b[0x76] = unk76
    struct.pack_into('<2f', b, 0xAC, *sizes)
    struct.pack_into('<I', b, 0x138, extra)
    struct.pack_into('<16f', b, 0xB4, *[t.rng.uniform(-1, 1) for _ in range(16)])
    struct.pack_into('<16f', b, 0xF4, *[t.rng.uniform(-1, 1) for _ in range(16)])
    t.bytes(bytes(b))
    return addr + 0x18


# -- pulse_arm_step ---------------------------------------------------------------------------------------------
def pulse_arm_step(t):
    t.ret = 'r0'
    k = _next()
    side = (0, 1, 1)[k % 3]
    extra = _extra(t, side=side, timer=(1, 2)[k % 2], step=t.rng.uniform(-0.5, 0.5),
                   angle=(0, 0x7000, 0x7F00, 0x100)[k % 4] if k % 5 else 0, amp=t.rng.uniform(-3, 3),
                   z=t.rng.uniform(-2, 2))
    arm = _arm(t, extra, state=(0, 1, 2, 2, 2, 1, 3)[k % 7], dead=(0, 0, 0, 1, 0)[k % 5], hold=0,
               unk76=(0, 4)[(k // 3) % 2], pos=(t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)),
               vel=(t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), 0.0))
    return [arm]


# -- pulse_arm_draw ---------------------------------------------------------------------------------------------
def pulse_arm_draw(t):
    t.shallow = True
    t.ret = None
    k = _next()
    _cam(t)
    extra = _extra(t)
    sizes = ((0.0, 0.0), (0.5, 0.0), (0.0, 0.5), (1.0, 2.0))[k % 4]
    arm = _arm(t, extra, team=(0, 1)[k % 2], sizes=sizes,
               pos=(t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)),
               rot=(t.rng.randint(-99, 99), t.rng.randint(-99, 99)), frame=t.rng.uniform(0.0, 3.0))
    return [arm]


# -- pulse_arm_make ---------------------------------------------------------------------------------------------
def pulse_arm_make(t):
    t.ret = 'r0'
    k = _next()
    arm = t.buf(0x18 + 0x13C + 0x40)                       # the task header (its end at +0xC), then the arm and room
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    _Calls(t).replace(PART_MAKE, 'ppipp')
    return [t.buf(0x40), (0x18, 0x20)[k % 2]]


# -- pulse_arm_update -------------------------------------------------------------------------------------------
BANKS = 0x8C1E3C44
FRAME_RUN = 0x8C174E04
RAND_SEED = 0x8C174E90
U = dict(stage_bar_set=0x8C08FF98, kill_fx_b=0x8C090568, snd_shot_play=0x8C07E1B0, task_end=0x8C079474,
         bolt_aim_c=0x8C09140C, follow_create=0x8C08E598, spin_create=0x8C08D804, seeker_create_a=0x8C0920F0,
         piece_create=0x8C08C404, njCalcPointEx=0x8C03C5E4, njPopMatrixEx=0x8C05A2DC, njPushMatrixEx=0x8C05A460,
         njRotateZ=0x8C05AAD0, njTranslate=0x8C05D18C, njTranslateEx=0x8C05D1F4)
NFRAMES = 60


def _cases():
    c = [dict(hp=0), dict(hp=0, hold=1, motion=2), dict(step=1), dict(step=1, hold=2, motion=4)]
    # hold 0: the motion settles
    for m in (0, 1, 2, 3, 4):
        for d in (0, 1):
            c.append(dict(hold=0, motion=m, done=d))
    # hold 1: motion 0 starts 1, 1 waits for its end, 2 fires every other tick, a point by bit 1
    for team in (0, 1, 2, 3):
        for tick in (0, 1, 2, 3, 6, 255):
            c.append(dict(hold=1, motion=2, tick=tick, team=team))
    c += [dict(hold=1, motion=m, done=d) for m in (0, 1, 3, 4) for d in (0, 1)]
    # hold 2, motion 3: the flashes start at frames 16 and 32, the motion's end starts motion 4
    for fr in (0.0, 15.5, 16.0, 16.5, 31.5, 32.0, 40.0):
        for d in (0, 1):
            c.append(dict(hold=2, motion=3, frame=fr, done=d, run=2))
    # hold 2, motion 4: a shot every 32 ticks, by bit 5, while the count lasts
    for tick in (0xF0, 0xF1, 0xE0, 0xDF, 0x20, 0x00, 0x1F, 0xFF):
        for team in (0, 1):
            for cnt in (0, 1, 5):
                c.append(dict(hold=2, motion=4, tick=tick, team=team, count=cnt, run=2))
    c += [dict(hold=2, motion=m, run=2) for m in (0, 1, 2)]
    # hold 2 with the spins: odd frames, the flags, the stop bytes, the count over 1, the bytes at 0xFF or not
    for run in (1, 3, 2):
        for f0, f1 in ((1, 0), (0, 1), (1, 1), (0, 0)):
            for cnt in (0, 1, 2, 9):
                for stops in ((0, 0), (1, 0), (0, 1), (1, 1)):
                    c.append(dict(hold=2, motion=_rng_motion(f0, f1, cnt), run=run, f=(f0, f1), count=cnt,
                                  stops=stops, team=(f0 + 2 * f1 + cnt + stops[0]) & 3,
                                  sa=(0xFF, 0xF1, 0, 0xF0)[(cnt + stops[1]) & 3],
                                  sb=(0xFF, 0, 0xF0, 0x10)[(cnt + stops[0] + f0) & 3]))
    c += [dict(hold=3, motion=2), dict(hold=7, motion=0, done=1), dict(hold=0xFF, motion=4)]
    return c


def _rng_motion(f0, f1, cnt):
    return (0, 1, 2, 3, 4)[(f0 + 2 * f1 + cnt) % 5]


CASES = _cases()


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _bank3(t):
    """bank 3, model 0: five motions of NFRAMES frames (motion_last, motion_step run for real)"""
    r = t.rng
    motions = t.words([t.words([r.getrandbits(32), NFRAMES, r.getrandbits(32)]) for _ in range(5)])
    entry = struct.pack('<5I', r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), motions)
    t.poke32(BANKS + 0x40 * 3 + 0x28, t.bytes(entry))


def pulse_arm_update(t):
    t.ret = None
    o = CASES[_index(t, 'pulse_arm_update') % len(CASES)]
    r = t.rng
    t.poke32(RAND_SEED, r.getrandbits(32))
    t.poke32(FRAME_RUN, o.get('run', r.getrandbits(8)))
    _bank3(t)
    c = _Calls(t)
    pt = 'ipp'
    rec = c.replace
    rec(U['stage_bar_set'], 'p', tag=1)
    rec(U['kill_fx_b'], 'ipppfi', tag=2, mem=((2, 3, 0, 4), (3, 3, 0, 4)))
    rec(U['snd_shot_play'], 'ph', tag=3, mem=((0, 3, 0, 4),))
    rec(U['task_end'], 'p', tag=4)
    rec(U['bolt_aim_c'], 'fipi', tag=5, mem=((1, 3, 0, 4),))
    rec(U['follow_create'], 'iipp-i', tag=6, mem=((3, 3, 0, 4),))
    rec(U['spin_create'], 'ifffpppii', tag=7)
    rec(U['seeker_create_a'], 'fipi', tag=8, mem=((1, 3, 0, 4),))
    rec(U['piece_create'], 'fcpp-i', tag=9, mem=((2, 3, 0, 4), (3, 2, 0, 4)))
    rec(U['njPushMatrixEx'], '', tag=11)
    rec(U['njPopMatrixEx'], '', tag=12)
    rec(U['njTranslateEx'], 'p', tag=13, mem=((0, 3, 0, 4),))
    rec(U['njTranslate'], 'ifff', tag=14)
    rec(U['njRotateZ'], 'ii', tag=15)
    rec(U['njCalcPointEx'], 'pp', tag=16, mem=((0, 3, 0, 4),),
        put=((1, [struct.unpack('<I', struct.pack('<f', r.uniform(-12.0, 12.0)))[0] for _ in range(3)]),))
    step = c.recorder('p', ret=o.get('step', 0), tag=10)
    extra = _extra(t)
    stops = o.get('stops', (r.randint(0, 1), r.randint(0, 1)))
    f = o.get('f', (r.randint(0, 1), r.randint(0, 1)))
    arm = _arm(t, extra, state=r.randint(0, 3), dead=0, hold=o.get('hold', 2), team=o.get('team', r.randint(0, 3)),
               sizes=(r.uniform(0, 1), r.uniform(0, 1)), pos=(r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-2, 2)),
               vel=(r.uniform(-1, 1), r.uniform(-1, 1), 0.0), unk76=o.get('count', r.randint(0, 4)),
               rot=(r.randint(-0x8000, 0x8000), r.randint(-0x8000, 0x8000)), motion=o.get('motion', r.randint(0, 4)),
               frame=o.get('frame', r.choice((0.0, 1.0, r.uniform(0, NFRAMES - 1.0), NFRAMES - 1.0, NFRAMES - 1.5,
                                              NFRAMES - 0.5))))
    off = arm - ARENA
    m = t.mem
    struct.pack_into('<H', m, off + 0x30, o.get('hp', r.randint(1, 100)))
    m[off + 0x69] = r.randint(0, 2)
    m[off + 0x6B] = o.get('done', r.randint(0, 1))
    m[off + 0x6C], m[off + 0x6D], m[off + 0x6E], m[off + 0x6F] = f[0], f[1], stops[0], stops[1]
    m[off + 0x75] = o.get('tick', r.getrandbits(8))
    m[off + 0xA8] = o.get('sa', r.choice((0, 0xF1, 0xFF, 0x80)))
    m[off + 0xA9] = o.get('sb', r.choice((0, 0xF1, 0xFF, 0x80)))
    struct.pack_into('<I', m, off + 0x134, step)
    return [arm]


pulse_arm_update.calls = len(CASES)

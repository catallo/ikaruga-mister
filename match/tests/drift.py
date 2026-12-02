"""tests for match/src/drift.c (tools/difftest.py; match/GUIDE.md says how they are written). A drift's work (0x13C bytes,
its task header before it) and its track (the extra area at +0x13C, which +0x138 points to) are built here. drift_make
and drift_launch make their task through a recorder for drift_launch (which gives a made work built by the test, with its
track pointer set), part_make and snd_midi_play are recorders; drift_launch_step runs deep (njSin and njCos run as the
game's); drift_draw is shallow: the model, the matrices, the sprites and the hit list are noted with their arguments."""
import random
import struct

from common import ARENA
from model import _Calls

SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'ii', 'njRotateY': 'ii',
    'njRotateZ': 'ii', 'njTranslateEx': 'b12', 'njGetMatrix': 'p', 'obj_model_draw_motion': 'fiipi>i',
    'hit_list_add': 'ip', 'rand_f': '>f', 'sprite_draw_here_z': 'fiib8i',
}
CAMERA = 0x8C1E7E90                 # DAT_8c1e7e90: the stage camera's work (its distance, an int, at +8)
_K = [0]


def _a(name):
    from main import _addr
    return _addr(name)


def _next():
    _K[0] += 1
    return (_K[0] - 1) % 25


def _camera(t):
    """the stage camera's work: its distance (an int) at +8 (poked)"""
    cam = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    struct.pack_into('<i', t.mem, cam - ARENA + 8, t.rng.randint(100, 2000))
    t.poke32(CAMERA, cam)


def _drift(t, state=None, visible=None):
    """a drift's work (0x13C bytes, its header before it): place, step, hit object, glows and matrices random; returns the
    work's address (its task header before it)"""
    hdr = bytes(0x18)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x13C))
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-50, 50))
    struct.pack_into('<ff', b, 0x10, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<i', b, 0x24, t.rng.randint(-0x8000, 0x8000))
    b[0x68] = t.rng.choice((0, 1, 2)) if state is None else state
    b[0x6A] = t.rng.randrange(256)
    struct.pack_into('<f', b, 0x70, t.rng.uniform(0.0, 2.0))
    b[0x74] = t.rng.choice((0, 2))
    b[0x76] = t.rng.choice((0, 2))
    b[0xA8] = t.rng.randrange(256)
    b[0xA9] = t.rng.randrange(256)
    struct.pack_into('<ff', b, 0xAC, t.rng.choice((-1.0, 0.0, 6.0, 12.5)), t.rng.choice((0.0, -3.0, 9.0)))
    b[0x2A] = t.rng.randrange(256)
    if visible is not None:
        b[0] = visible
    return t.bytes(hdr + bytes(b)) + 0x18


def _track(t, angle=None, n=None):
    """a drift's track (0x28 bytes): its n, its start and end (x, y, z), its angle and its sweep"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x28))
    struct.pack_into('<H', b, 0, t.rng.randrange(0x40) if n is None else n)
    struct.pack_into('<6f', b, 4, *[t.rng.uniform(-30, 30) for _ in range(6)])
    struct.pack_into('<iI', b, 0x1C, t.rng.randint(-0x100, 0x4100) if angle is None else angle,
                     t.rng.choice((0x20000, 0xFFFE0000)))
    return t.bytes(bytes(b))


# -- drift_make -----------------------------------------------------------------------------------------------------
def drift_make(t):
    """a drift made (task_create deep: its work; the last five runs have none) with its part recorded (noting the owner and
    the part's spec); the extra 0 to 0x80 bytes"""
    t.ret = 'r0'
    _Calls(t).replace(_a('part_make'), 'ppiii', tag=1)
    owner = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    return [owner, t.u32(0, 0x80)]


# -- drift_draw -----------------------------------------------------------------------------------------------------
def drift_draw(t):
    """a drift's model drawn (shallow): its place less the camera's distance, its angles, the model's result (0 or not
    by the run), the hit list when it is not shown, the two glows (sizes from their floats, and the colour by the flag)"""
    t.shallow = True
    _camera(t)
    return [_drift(t)]


# -- drift_launch ---------------------------------------------------------------------------------------------------
def drift_launch(t):
    """a drift launched from a point (its work made by the task recorder, its track set; the part recorded; the sound
    recorded), the sweep by the sign of its x; the made work is 0 for one run in 25"""
    t.ret = 'r0'
    k = _next()
    hdr = bytes(0x18)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x13C + 0x28))  # drift_make sets its track (+0x138) itself
    struct.pack_into('<3f', w, 4, 0.0 if k % 5 == 0 else t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-50, 50))
    w[0x68] = 0
    made = t.bytes(hdr + bytes(w)) + 0x18
    c = _Calls(t)
    c.replace(_a('task_create'), 'ppii>p', ret=made if k % 25 != 24 else 0, tag=1)
    c.replace(_a('part_make'), 'ppiii', tag=2)
    c.replace(_a('snd_midi_play'), 'pi>i', ret=0, tag=3)
    src = bytearray(t.rng.getrandbits(8) for _ in range(0x30))
    struct.pack_into('<3f', src, 0x18, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-3, 3))
    return [t.bytes(bytes(src))]


# -- drift_launch_step ----------------------------------------------------------------------------------------------
def drift_launch_step(t):
    """a drift's step: the state 0 (the curve; its angle at 0x2000 on the step, past the curve), 1 (its flag clear or not),
    2 (frames past 45 or not; visible or not; the drift going left or right), 3 (no state: nothing), with its track"""
    t.ret = 'r0'
    k = _next()
    state = k % 4
    angle = (0x1F00, 0x1000, 0x3F80, 0x100, -0x800, 0x4000, 0x3E00)[k % 7]
    w = _drift(t, state=state, visible=(k // 4) % 2)
    struct.pack_into('<B', t.mem, w - ARENA + 0x76, 2 if (k // 4) % 2 else 0)
    struct.pack_into('<f', t.mem, w - ARENA + 4, 1.0 if (k // 8) % 2 else -1.0)
    track = _track(t, angle=angle, n=(0x30 if k % 3 else 0x10))
    struct.pack_into('<I', t.mem, w - ARENA + 0x138, track)
    return [w]


# -- drift_update ---------------------------------------------------------------------------------------------------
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
    for m in (0, 1, 2, 3, 4):                                   # hold 0: the motion settles
        for d in (0, 1):
            c.append(dict(hold=0, motion=m, done=d))
    for team in (0, 1, 2, 3):                                   # hold 1: motion 2 fires every other tick
        for tick in (0, 1, 2, 3, 6, 255):
            c.append(dict(hold=1, motion=2, tick=tick, team=team))
    c += [dict(hold=1, motion=m, done=d) for m in (0, 1, 3, 4) for d in (0, 1)]
    for fr in (0.0, 15.5, 16.0, 16.5, 31.5, 32.0, 40.0):        # hold 2, motion 3: the glows start at 16 and 32
        for d in (0, 1):
            c.append(dict(hold=2, motion=3, frame=fr, done=d, run=2))
    for tick in (0xF0, 0xF1, 0xE0, 0xDF, 0x20, 0x00, 0x1F, 0xFF):   # hold 2, motion 4: a shot every 32 ticks
        for team in (0, 1):
            for cnt in (0, 1, 5):
                c.append(dict(hold=2, motion=4, tick=tick, team=team, count=cnt, run=2))
    c += [dict(hold=2, motion=m, run=2) for m in (0, 1, 2)]
    for run in (1, 3, 2):                                       # hold 2 with the spins
        for f0, f1 in ((1, 0), (0, 1), (1, 1), (0, 0)):
            for cnt in (0, 1, 2, 9):
                for stops in ((0, 0), (1, 0), (0, 1), (1, 1)):
                    c.append(dict(hold=2, motion=(0, 1, 2, 3, 4)[(f0 + 2 * f1 + cnt) % 5], run=run, f=(f0, f1),
                                  count=cnt, stops=stops, team=(f0 + 2 * f1 + cnt + stops[0]) & 3,
                                  sa=(0xFF, 0xF1, 0, 0xF0)[(cnt + stops[1]) & 3],
                                  sb=(0xFF, 0, 0xF0, 0x10)[(cnt + stops[0] + f0) & 3]))
    c += [dict(hold=3, motion=2), dict(hold=7, motion=0, done=1), dict(hold=0xFF, motion=4)]
    return c


CASES = _cases()


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _bank2(t):
    """bank 2, model 3: five motions of NFRAMES frames (motion_last, motion_step run for real)"""
    r = t.rng
    motions = t.words([t.words([r.getrandbits(32), NFRAMES, r.getrandbits(32)]) for _ in range(5)])
    entries = b''.join(struct.pack('<5I', *[r.getrandbits(32) for _ in range(4)], motions) for _ in range(4))
    t.poke32(BANKS + 0x40 * 2 + 0x28, t.bytes(entries))


def drift_update(t):
    t.ret = None
    o = CASES[_index(t, 'drift_update') % len(CASES)]
    r = t.rng
    t.poke32(RAND_SEED, r.getrandbits(32))
    t.poke32(FRAME_RUN, o.get('run', r.getrandbits(8)))
    _bank2(t)
    c = _Calls(t)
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
    d = _drift(t, state=r.randint(0, 3), visible=0)
    off = d - ARENA
    m = t.mem
    struct.pack_into('<3f', m, off + 4, r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-2, 2))
    struct.pack_into('<2f', m, off + 0x10, r.uniform(-1, 1), r.uniform(-1, 1))
    struct.pack_into('<ii', m, off + 0x20, r.randint(-0x8000, 0x8000), r.randint(-0x8000, 0x8000))
    m[off + 0x2A] = o.get('team', r.randint(0, 3))
    struct.pack_into('<H', m, off + 0x30, o.get('hp', r.randint(1, 100)))
    m[off + 0x69] = r.randint(0, 2)
    m[off + 0x6A] = o.get('motion', r.randint(0, 4))
    m[off + 0x6B] = o.get('done', r.randint(0, 1))
    f = o.get('f', (r.randint(0, 1), r.randint(0, 1)))
    stops = o.get('stops', (r.randint(0, 1), r.randint(0, 1)))
    m[off + 0x6C], m[off + 0x6D], m[off + 0x6E], m[off + 0x6F] = f[0], f[1], stops[0], stops[1]
    struct.pack_into('<f', m, off + 0x70, o.get('frame', r.choice((0.0, 1.0, r.uniform(0, NFRAMES - 1.0),
                                                                    NFRAMES - 1.0, NFRAMES - 1.5, NFRAMES - 0.5))))
    m[off + 0x74] = o.get('hold', 2)
    m[off + 0x75] = o.get('tick', r.getrandbits(8))
    m[off + 0x76] = o.get('count', r.randint(0, 4))
    m[off + 0xA8] = o.get('sa', r.choice((0, 0xF1, 0xFF, 0x80)))
    m[off + 0xA9] = o.get('sb', r.choice((0, 0xF1, 0xFF, 0x80)))
    struct.pack_into('<I', m, off + 0x134, step)
    return [d]


drift_update.calls = len(CASES)

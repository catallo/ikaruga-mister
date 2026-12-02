"""tests for match/src/boss2_part.c (tools/difftest.py; match/GUIDE.md says how they are written). The part's
model and its sounds, the matrix calls and the stage's events are shallow (noted with their arguments, given back
what the test chooses through _Calls); the mover runs deep with its sounds as recorders."""
import struct

from model import _Calls
from common import ARENA

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
PART_MAKE_SPEC = 0x40
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'ifff', 'njTranslateEx': 'p', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi',
    'njCalcPointEx': 'b12p', 'obj_model_draw_motion': 'fiipi>i', 'hit_list_add': 'ip',
    'boss2_part_point': 'p', 'part_make': 'ppiii', 'stage_bar_set': 'p', 'kill_fx_b': 'ipppfi',
    'snd_shot_play': 'pi>i', 'snd_shot_move': 'ip', 'snd_shot_stop': 'i', 'snd_midi_stop': 'i',
    'snd_midi_play': 'pi>i', 'snd_midi_playing': 'ii>i', 'snd_shot_fade': 'ii', 'motion_step': 'iiipf>i',
    'lbeam_make_half': 'iiiii',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _part(t, hp=1, culled=0, mflags=1, phase=0, motion=0, frame=0.0, shot=-1, midi=-1, track=(0, 0, 0, 0, 0, 0),
          vel=(0.0, 0.0, 0.0), step=0, n_extra=12):
    """a part's work (its 0x18-byte header before it, its track block at +0x88): the fields set, the rest junk.
    Returns the work's address."""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x88 + n_extra))
    o = 0x18
    struct.pack_into('<3f', b, o + 4, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<3f', b, o + 0x10, *vel)
    struct.pack_into('<3i', b, o + 0x1C, 0, t.rng.choice((0, 0x1000, -0x2000)), t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<H', b, o + 0x30, hp)
    struct.pack_into('<B', b, o + 0x2A, t.rng.getrandbits(8))
    b[o] = culled
    b[o + 0x68] = mflags
    b[o + 0x69] = phase
    b[o + 0x6A] = motion
    b[o + 0x6B] = t.rng.getrandbits(8)
    struct.pack_into('<f', b, o + 0x6C, frame)
    b[o + 0x70] = shot & 0xFF
    b[o + 0x71] = midi & 0xFF
    struct.pack_into('<3f', b, o + 0x74, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<I', b, o + 0x80, step)
    struct.pack_into('<I', b, o + 0x84, 0)
    struct.pack_into('<6H', b, o + 0x88, *track)
    base = t.bytes(bytes(b))
    struct.pack_into('<I', t.mem, base - ARENA + o + 0x84, base + o + 0x88)   # the track block: the work's +0x88
    return base + 0x18


def _track(t, frame, total, fade, timer, hold0, hold1):
    return (total, fade, frame, timer, hold0, hold1)


# -- boss2_part_end -------------------------------------------------------------------------------------------
def boss2_part_end(t):
    t.ret = None
    t.shallow = True
    shot = t.rng.choice((-1, 0, 1, 2, 3))
    midi = t.rng.choice((-1, 0, 1, 2, 3))
    return [_part(t, shot=shot, midi=midi)]


# -- boss2_part_point -----------------------------------------------------------------------------------------
def boss2_part_point(t):
    t.ret = None
    t.shallow = True
    return [_part(t, vel=(t.rng.uniform(-3, 3), 0.0, 0.0))]


# -- boss2_part_draw ------------------------------------------------------------------------------------------
def boss2_part_draw(t):
    t.ret = None
    t.shallow = True
    dist = t.rng.randint(-500, 500)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, dist & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    return [_part(t, culled=0, motion=t.rng.randint(0, 3), frame=t.rng.uniform(0, 60))]


# -- boss2_part_update ----------------------------------------------------------------------------------------
def boss2_part_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(0x8C08FF98, 'p')                                        # stage_bar_set
    c.replace(0x8C090568, 'ipppfi')                                   # kill_fx_b
    c.replace(0x8C07E1B0, 'pi>i', ret=0x5)                           # snd_shot_play
    c.replace(0x8C07E220, 'ip')                                       # snd_shot_move
    c.replace(0x8C07CC64, 'iiipf>i', ret=t.rng.randint(0, 1))        # motion_step
    c.replace(0x8C079474, 'p')                                        # task_end
    c.replace(0x8C0AA424, 'p')                                        # boss2_part_point (its matrix calls)
    # the mover: a recorder that answers 0 (go on) or 1 (end), or the real one (boss2_part_track)
    step = c.recorder('p', ret=k % 2) if k % 3 else 0x8C0AA614
    hp = 0 if k % 5 == 4 else t.rng.randint(1, 9)
    w = _part(t, hp=hp, phase=0, shot=t.rng.choice((-1, 2)), step=step, midi=-1,
              vel=(0.0, 0.0, 0.0))
    return [w]


# -- boss2_part_make ------------------------------------------------------------------------------------------
def boss2_part_make(t):
    t.ret = 'r0'
    k = _next() - 1
    arm = t.buf(0x18 + 0x88 + 12) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    c.replace(0x8C0AA424, 'p')                                        # boss2_part_point (its own test)
    spec = t.buf(PART_MAKE_SPEC)
    return [spec, t.rng.choice((0, 12))]


# -- boss2_part_track -----------------------------------------------------------------------------------------
# (frame, total, fade, timer, hold0, hold1) and the phase, culled and speed the 25 calls go through
TRACK_CASES = [
    dict(frame=70, total=100, fade=80, phase=0, timer=0, hold=(5, 3), culled=0, vel=(1.0, 0.0, 0.0)),
    dict(frame=100, total=100, fade=80, phase=0, timer=9, hold=(3, 3), culled=0, vel=(0.0, 0.0, 0.0)),
    dict(frame=160, total=100, fade=150, phase=1, timer=2, hold=(1, 5), culled=0, vel=(2.0, 0.5, 0.0)),
    dict(frame=150, total=100, fade=150, phase=1, timer=9, hold=(1, 3), culled=0, vel=(2.0, 0.5, 0.0)),
    dict(frame=5, total=100, fade=80, phase=2, timer=0, hold=(1, 1), culled=1, vel=(0.0, 0.0, 0.0)),
    dict(frame=5, total=100, fade=80, phase=2, timer=0, hold=(1, 1), culled=0, vel=(0.0, 0.1, 0.0)),
    dict(frame=5, total=100, fade=80, phase=2, timer=0, hold=(1, 1), culled=0, vel=(0.0, 0.5, 0.0)),
    dict(frame=5, total=100, fade=80, phase=0, timer=0, hold=(0, 1), culled=0, vel=(0.0, 0.0, 0.0)),
    dict(frame=40, total=100, fade=80, phase=1, timer=0, hold=(1, 0), culled=0, vel=(-1.0, 0.0, 0.0)),
    dict(frame=0, total=0, fade=0, phase=0, timer=0, hold=(9, 9), culled=0, vel=(0.5, 0.0, 0.0)),
    dict(frame=130, total=100, fade=80, phase=2, timer=3, hold=(9, 9), culled=0, vel=(3.0, 0.19, 0.0)),
    dict(frame=99, total=100, fade=99, phase=1, timer=4, hold=(9, 2), culled=1, vel=(0.2, 0.0, 0.0)),
    dict(frame=12, total=100, fade=80, phase=5, timer=7, hold=(9, 1), culled=0, vel=(0.0, 0.0, 0.0)),
    dict(frame=61, total=100, fade=80, phase=0, timer=60, hold=(4, 4), culled=0, vel=(0.0, 0.0, 0.0)),
    dict(frame=200, total=100, fade=80, phase=2, timer=1, hold=(4, 4), culled=0, vel=(0.0, -0.3, 0.0)),
    dict(frame=102, total=100, fade=80, phase=1, timer=3, hold=(4, 4), culled=0, vel=(1.0, 0.0, 0.0)),
    dict(frame=7, total=100, fade=80, phase=1, timer=1, hold=(4, 4), culled=0, vel=(1.0, 0.0, 0.0)),
    dict(frame=70, total=100, fade=80, phase=0, timer=0, hold=(5, 3), culled=1, vel=(1.0, 0.0, 0.0)),
    dict(frame=100, total=100, fade=99, phase=2, timer=0, hold=(5, 3), culled=0, vel=(1.0, 0.0, 0.0)),
    dict(frame=160, total=100, fade=80, phase=1, timer=0, hold=(5, 3), culled=0, vel=(1.0, 0.0, 0.0)),
    dict(frame=50, total=100, fade=50, phase=2, timer=5, hold=(5, 3), culled=0, vel=(0.0, 0.05, 0.0)),
    dict(frame=0, total=60, fade=30, phase=0, timer=0, hold=(0, 0), culled=0, vel=(0.0, 0.0, 0.0)),
    dict(frame=45, total=75, fade=30, phase=1, timer=2, hold=(0, 0), culled=0, vel=(-2.0, 0.0, 0.0)),
    dict(frame=33, total=100, fade=80, phase=2, timer=0, hold=(1, 1), culled=0, vel=(0.0, 0.1999, 0.0)),
    dict(frame=101, total=100, fade=80, phase=0, timer=0, hold=(1, 1), culled=0, vel=(0.0, 0.0, 0.0)),
]


def boss2_part_track(t):
    t.ret = 'r0'
    k = _next() - 1
    case = TRACK_CASES[k]
    c = _Calls(t)
    c.replace(0x8C07DD44, 'pi>i', ret=t.rng.randint(0, 3))          # snd_midi_play
    c.replace(0x8C07E1B0, 'pi>i', ret=t.rng.randint(0, 3))          # snd_shot_play
    c.replace(0x8C07E3B4, 'ii', ret=0)                              # snd_shot_fade
    c.replace(0x8C07E710, 'ii>i', ret=t.rng.randint(0, 3))          # snd_midi_playing
    c.replace(0x8C093B88, 'iiiii', ret=0)                           # lbeam_make_half
    tr = _track(t, case['frame'], case['total'], case['fade'], case['timer'], *case['hold'])
    w = _part(t, culled=case['culled'], phase=case['phase'], mflags=1, motion=0,
              frame=t.rng.uniform(0, 9), shot=t.rng.choice((-1, 2)), midi=t.rng.choice((-1, 1)),
              vel=case['vel'], track=tr)
    return [w]

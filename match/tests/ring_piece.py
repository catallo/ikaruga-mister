"""tests for match/src/ring_piece.c (tools/difftest.py; match/GUIDE.md says how they are written). A piece's work is
0x94 bytes with its spin at +0x94 (its +0x90 points to it), its task header before it; a ring of twelve's work is 0x34
bytes with the pieces at +4. part_make and task_end are recorders (their arguments noted); task_create, motion_last and
the sines run as the game's."""
import struct

from common import ARENA
from model import _Calls

SIGS = {'task_create': 'ppii>p', 'part_make': 'ppiii', 'task_end': 'p', 'njSin': 'i>f', 'njCos': 'i>f',
        'motion_last': 'ii>f', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'ii',
        'njRotateY': 'ii', 'njRotateZ': 'ii', 'obj_model_draw_motion': 'fiipi>i', 'model_draw': 'ii>i',
        'hit_list_add': 'ip', 'bolt_aim_b': 'fipi', 'bolt_fire': 'ip-i', 'kill_fx': 'ippiif',
        'bullet_create': 'ippiifff', 'snd_shot_play': 'pi', 'stage_bar_set': 'p', 'follow_create': 'iipp-i'}
PART_MAKE, TASK_END = 0x8C093C3C, 0x8C079474
NJ_PUSH, NJ_POP, NJ_TRANSLATE, NJ_ROTATE_Z, NJ_CALC_POINT = 0x8C05A460, 0x8C05A2DC, 0x8C05D18C, 0x8C05AAD0, 0x8C03C5E4
CAM, STEP = 0x8C1E7E90, 0x8C0C31E4        # the camera's work pointer; the game's step (a piece's +0x8C at make)
DRAW_MODEL, MODEL_DRAW, HIT_LIST_ADD = 0x8C090118, 0x8C07AB1C, 0x8C08A5E4
BOLT_AIM_B, BOLT_FIRE, KILL_FX, BULLET_CREATE = 0x8C0913E4, 0x8C0913BC, 0x8C0904D0, 0x8C08B5FC
SND_SHOT_PLAY, STAGE_BAR_SET, FOLLOW_CREATE = 0x8C07E1B0, 0x8C08FF98, 0x8C08E598
BANKS = 0x8C1E3C44                  # the banks, 0x40 bytes each; +0x28 a bank's models (0x14 bytes each): motion_last's
_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25


def _put(t, a, off, fmt, *vals):
    """write vals (struct fmt) at offset off of the work (or any arena address) a"""
    struct.pack_into(fmt, t.mem, a - ARENA + off, *vals)


def _bank(t):
    """bank 2 with two models, each with two motions, so that motion_last (0x20001: model 1, motion 1) reads a motion
    (without it the game's motion_last reads a null pointer and the run ends there in both)"""
    r = t.rng
    entries = b''
    for _ in range(2):
        motions = t.words([t.words([r.getrandbits(32), r.randrange(2, 300), r.getrandbits(32)]) for _ in range(2)])
        entries += struct.pack('<5I', r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.getrandbits(32),
                               motions)
    t.poke32(BANKS + 0x40 * 2 + 0x28, t.bytes(entries))


def _owner(t):
    """an owner's work: junk, its team at +0x39; returns its address"""
    return t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))


def _piece(t, dying, angle=None, radius=None):
    """a piece's work (0x94 bytes, its spin at +0x94 with angle, turn 0x4000 and radius) with its task header before it
    (dying at +1); returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x94 + 0x18))
    a = t.bytes(bytes(hdr) + bytes(w)) + 0x18
    struct.pack_into('<I', t.mem, a - ARENA + 0x90, a + 0x94)
    s = a - ARENA + 0x94
    struct.pack_into('<B3xi', t.mem, s, t.rng.randrange(256), t.u32(0, 0xFFFF) if angle is None else angle)
    struct.pack_into('<HxxIf', t.mem, s + 8, t.rng.randrange(0x10000), 0x4000,
                     t.rng.uniform(-40, 40) if radius is None else radius)
    struct.pack_into('<i', t.mem, s + 0x14, t.rng.randrange(1 << 16))
    return a


# -- ring_piece_task_make -----------------------------------------------------------------------------------------
def ring_piece_task_make(t):
    """the work from task_create (deep: its header and list) with the part made from the owner (recorded); extra 0 to
    0x94 bytes"""
    t.ret = 'r0'
    _Calls(t).replace(PART_MAKE, 'ppiii', tag=1)
    return [_owner(t), t.u32(0, 0x94)]


# -- ring_piece_place -----------------------------------------------------------------------------------------------
def ring_piece_place(t):
    """a piece at a random angle and radius: its place from both sines (deep)"""
    t.ret = None
    k = _next()
    a = _piece(t, 0, angle=t.u32(0, 0xFFFF), radius=(0.0, 25.0, -13.5, 40.0, 1.0)[k % 5])
    return [a]


# -- ring_piece_make ------------------------------------------------------------------------------------------------
def ring_piece_make(t):
    """a piece of a ring at a twelfth of a turn steps: made (task_create, the part recorded, motion_last run)"""
    t.ret = 'r0'
    _Calls(t).replace(PART_MAKE, 'ppiii', tag=1)
    _bank(t)
    k = _next()
    return [_owner(t), (k * 0x1555) & 0xFFFF]


# -- ring12_update --------------------------------------------------------------------------------------------------
def ring12_update(t):
    """slots empty (0), alive (1) or ended (2) by (k * 7 + i * 5) % 3; the count is the ended ones (the ring ends, on
    k % 4 == 0) or more; task_end is noted on the ending"""
    t.ret = None
    k = _next()
    _Calls(t).replace(TASK_END, 'p', tag=1)
    kinds = [(k * 7 + i * 5) % 3 for i in range(12)]
    n_dead = kinds.count(2)
    count = n_dead if k % 4 == 0 else n_dead + 1 + k % 5
    w = bytearray(0x38)                 # a thirteenth word past the twelve: the loop must not read it
    w[0] = count
    for i, kind in enumerate(kinds):
        if kind:
            struct.pack_into('<I', w, 4 + 4 * i, _piece(t, 1 if kind == 2 else 0))
    if k % 2 == 0:
        struct.pack_into('<I', w, 0x34, _piece(t, 1))
    hdr = bytes(0x18)
    return [t.bytes(hdr + bytes(w)) + 0x18]


# -- ring12_make ----------------------------------------------------------------------------------------------------
def ring12_make(t):
    """a ring of twelve with its twelve pieces (task_create, twelve pieces made); its owner's team any"""
    t.ret = 'r0'
    _Calls(t).replace(PART_MAKE, 'ppiii', tag=1)
    _bank(t)
    return [_owner(t)]


# -- ring_piece_draw ------------------------------------------------------------------------------------------------
def ring_piece_draw(t):
    """a piece's draw, shallow: its matrix calls, its model (the stub's answer 0 to 3: its hit object listed while 0)
    and the team's model are noted; the camera's distance is poked, the piece's place and size kept sane"""
    t.ret = None
    t.shallow = True
    k = _next()
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    a = _piece(t, 0)
    _put(t, a, 4, '<3f', t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))
    _put(t, a, 0x6C, '<f', t.rng.uniform(0, 60))
    _put(t, a, 0x6B, '<B', k % 3)
    _put(t, a, 0x2A, '<B', k & 3)              # its team: bit 1 the 0x10000 flag, bit 0 the hit kind
    return [a]


# -- ring_piece_update ----------------------------------------------------------------------------------------------
def ring_piece_update(t):
    """a piece's update: its stage event, then with its hit points out (every fifth call) the burst (kill_fx, two
    bullets in mode 1, the sound and the end); else its step (the game's, through its +0x8C), its motion (deep), its
    matrix and its follow when its draw is due; the game's step ends the piece in phase 3 past 0x3FFF"""
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(STAGE_BAR_SET, 'p', tag=1)
    c.replace(KILL_FX, 'ippiif', tag=2)
    c.replace(BULLET_CREATE, 'ippiifff', tag=3)
    c.replace(SND_SHOT_PLAY, 'pi', tag=4)
    c.replace(TASK_END, 'p', tag=5)
    c.replace(FOLLOW_CREATE, 'iipp-i', tag=6)
    c.replace(NJ_PUSH, '', tag=7)                  # the matrix stack is not set up here: its calls are recorded
    c.replace(NJ_POP, '', tag=8)
    c.replace(NJ_TRANSLATE, 'ifff', tag=9)
    c.replace(NJ_ROTATE_Z, 'ii', tag=10)
    c.replace(NJ_CALC_POINT, '-p', tag=11, put=[(1, [t.rng.getrandbits(32) for _ in range(3)])])
    _bank(t)
    a = _piece(t, 0)
    s = a + 0x94
    dead = k % 5 == 0
    _put(t, a, 0x30, '<H', 0 if dead else t.rng.randrange(1, 0x10000))      # hit points
    _put(t, a, 0x2A, '<B', k & 3)                                       # team: the kind and the flag
    _put(t, a, 0x6B, '<B', k & 1)                                       # mode 1 throws bullets when dead
    _put(t, a, 0x69, '<B', k % 3)                                       # state: the motion's flags
    _put(t, a, 0x6A, '<B', k % 4)                                       # phase of the step
    _put(t, a, 0x68, '<B', (k // 3) & 1)                                # draw due
    _put(t, a, 0x70, '<f', t.rng.uniform(0.5, 2.0))                     # scale
    _put(t, a, 0x6C, '<f', t.rng.uniform(0.0, 1.0))                     # size (the motion's frame)
    _put(t, a, 0x8C, '<I', STEP)
    phase = k % 4
    count = [[0x1F00, 0x2F80, 0x3E00, 0x3F00], [0x0100, 0x0100, 0x0100, 0x0100],
             [0x78, 0x10, 0x77, 0x40], [0x0100, 0x3EFF, 0x3F00, 0x2000]][phase][(k // 4) % 4]
    _put(t, a, 0x6A, '<B', phase)
    _put(t, s, 0x14, '<i', count)
    _put(t, s, 0x0C, '<i', [0x7F00, 0x8100, 0x7FFF, 0x7F00][(k // 4) % 4])   # turn: 0x7FFF is the edge
    return [a]


# -- ring_piece_step ------------------------------------------------------------------------------------------------
def ring_piece_step(t):
    """a piece's step (deep: its sines run as the game's): its spin's phase (k % 4), its counts for each phase, its
    timer (a bolt through bolt_aim_b, recorded, on every fifth frame of phase 2), its place"""
    t.ret = 'r0'
    k = _next()
    _Calls(t).replace(BOLT_AIM_B, 'fipi', tag=1)
    a = _piece(t, 0, angle=t.u32(0, 0xFFFF), radius=(0.0, 25.0, -13.5, 40.0, 1.0)[k % 5])
    s = a + 0x94
    phase = k % 5
    count = [[0x1F00, 0x2F80, 0x3E00, 0x3F00], [0x0100] * 4,
             [0x10, 0x40, 0x77, 0x78], [0x0100, 0x3EFF, 0x3F00, 0x2000], [0x0100] * 4][phase][(k // 5) % 4]
    _put(t, a, 0x6A, '<B', phase)
    _put(t, a, 0x69, '<B', k % 3)
    _put(t, a, 0x6B, '<B', k & 1)
    _put(t, a, 0x2A, '<B', (k // 2) & 1)
    _put(t, a, 0x2B, '<B', 1 - ((k // 2) & 1))   # the neighbouring byte: the opposite bit, so a read of it shows
    _put(t, a, 0x68, '<B', 0)
    _put(t, a, 0x6C, '<f', 0.25)
    _put(t, a, 0x70, '<f', 1.0)
    _put(t, s, 0x08, '<H', k + (2 if phase == 3 else 3 if (k // 5) % 2 == 0 else 1))   # phase 3 too: a bolt there is wrong         # the timer (bolts when a multiple of 5)
    _put(t, s, 0x14, '<i', count)
    _put(t, s, 0x0C, '<i', [0x7F00, 0x8100, 0x7FFF, 0x7F00][(k // 4) % 4])   # turn: 0x7FFF is the edge
    return [a]


# -- ring_piece_shoot -----------------------------------------------------------------------------------------------
def ring_piece_shoot(t):
    """a shot piece's step (deep): its phase (k % 4), its timer (30 turns to phase 1, fires on a multiple of four from 4),
    its speed and z speed, its turn about x; bolt_fire is recorded with its velocity"""
    t.ret = 'r0'
    k = _next()
    _Calls(t).replace(BOLT_FIRE, 'ip-i', tag=1, mem=[(2, 3, 0, 4)])
    a = _piece(t, 0)
    s = a + 0x94
    _put(t, a, 0x6A, '<B', k % 4)                                       # phase
    _put(t, a, 0x00, '<B', (k // 4) & 1)                                # visible (phase 2 ends on it)
    _put(t, a, 0x2A, '<B', k & 1)                                       # team: the bolt's kind
    _put(t, a, 0x68, '<B', 0)
    _put(t, a, 0x6B, '<B', (k // 2) & 1)
    _put(t, a, 0x1C, '<i', [0, -0x7000, -0x7800, -0x8000, 0x1000][(k // 4) % 5])  # rot_x: -0x7800 is the edge
    _put(t, s, 0x00, '<H', [0x1E, 0x08, 0x3C, 0x0C, 0x03, 0x04, 0x1D][k % 7])  # timer: 4 is the edge
    _put(t, s, 0x04, '<i', [0, 0x2C0, 0x300, 0x500][(k // 4) % 4])     # speed
    _put(t, s, 0x08, '<f', [0.0, 0.05, 0.1, 0.3][(k // 4) % 4])         # z speed
    _put(t, a, 0x10, '<2f', t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))  # prev_x, prev_y: the change
    _put(t, a, 0x18, '<f', t.rng.uniform(-1, 1))                        # unk_18: the bolt's z speed
    return [a]

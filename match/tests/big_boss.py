"""tests for match/src/big_boss.c (tools/difftest.py; match/GUIDE.md says how they are written). The big boss's work (0x6C4
bytes, its task header before it, junk as the board's is) is built here; an arm is one of its three 0x118-byte parts,
its count, fraction and pieces (hit objects: kind at +0, hit points at +8) set. point_to_field and polar_point are run
(they are pure maths); piece_spawn and FUN_8c0beb30 are recorders (_Calls) that note their arguments."""
import struct

from model import _Calls

# the state is a byte, extended before the switch's test below zero: a value of 0 to 255 is never below zero there
UNREACHED = {'big_boss_update': 'the state byte is zero-extended first: its test below zero (8C0BD98C) never takes the branch'}

SIGS = {'task_create': 'ppii>p', 'model_nodes_open': 'i>p', 'obj_make': 'ppchhpp', 'boss_arm_make': 'pp'}
_CALLS = [0]
PIECE_SPAWN, FUN_8C0BEB30, POLAR_POINT = 0x8C08C4F4, 0x8C0BEB30, 0x8C0796E0
MODEL_DRAW_NODES, SPRITE_DRAW_HERE_Z, HIT_LIST_ADD, BOSS_ARM_DRAW = 0x8C07AD7C, 0x8C07B2C8, 0x8C08A5E4, 0x8C0BD21C


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _work(t, arms=None, core=None, fields=()):
    """the big boss's work (0x6C4 bytes) with its task header before it; returns its address. arms: for each of the three
    arms (count, fraction, [hit points of the four pieces], [kinds of the four]); core: the core's address (else junk);
    fields: (offset from the work, struct format, value) written after"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x6C4))
    struct.pack_into('<I', b, 0x18, core if core is not None else t.buf(0x380))
    for i, (count, frac, hps, kinds) in enumerate(arms or []):
        base = 0x18 + 0x9C + 0x118 * i
        b[base] = count
        struct.pack_into('<f', b, base + 4, frac)
        for k in range(4):
            struct.pack_into('<H', b, base + 0x18 + 0x40 * k, kinds[k])
            struct.pack_into('<H', b, base + 0x18 + 0x40 * k + 8, hps[k])
    for off, fmt, value in fields:
        struct.pack_into(fmt, b, 0x18 + off, *(value if isinstance(value, tuple) else (value,)))
    return t.bytes(bytes(b)) + 0x18


# -- big_boss_point ---------------------------------------------------------------------------------------------
def big_boss_point(t):
    t.ret = None
    k = _next()
    return [_work(t), k % 6]


# -- big_boss_arm_step ------------------------------------------------------------------------------------------
def big_boss_arm_step(t):
    t.ret = None
    k = _next()
    # (count, fraction, the four pieces' hit points, their kinds): every count, a piece dead and alive at the count, the
    # fraction below, at and above 1, the last piece going (count 3) and the kind's bits set or clear
    cases = [
        (0, 0.0, (0, 0, 0, 0), (0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF)),
        (0, 0.0, (40, 0, 0, 0), (0x00FF, 0xFFFF, 0xFFFF, 0xFFFF)),
        (1, 0.0, (80, 1, 0, 0), (0x0082, 0x0082, 0xFFFF, 0xFFFF)),
        (1, 0.0, (0, 79, 0, 0), (0x0082, 0xFFFF, 0xFFFF, 0xFFFF)),
        (2, 0.0, (80, 60, 0, 0), (0x0082, 0x0082, 0xFFFF, 0xFFFF)),
        (2, 0.0, (1, 0, 0, 0), (0x0082, 0x00FF, 0x1234, 0xFFFF)),
        (3, 0.0, (0, 1, 1, 0), (0xFFFF, 0x0082, 0x00FF, 0xFFFF)),
        (3, 0.0, (5, 0, 0, 0), (0xFFFF, 0x0082, 0x0082, 0xFFFF)),
        (4, 0.5, (0, 0, 0, 0), (0x0082, 0x0082, 0x0082, 0x0082)),
        (4, 0.995, (0, 0, 0, 0), (0x0082, 0x0082, 0x0082, 0x0082)),
        (4, 1.0, (0, 0, 0, 0), (0x0082, 0x0082, 0x0082, 0x0082)),
        (4, 1.5, (0, 0, 0, 0), (0x0082, 0x0082, 0x0082, 0x0082)),
    ]
    count, frac, hps, kinds = cases[k % len(cases)]
    if k >= len(cases):
        count = t.rng.randint(0, 4)
        frac = t.rng.uniform(0.0, 1.5)
        hps = tuple(t.rng.choice((0, 0, 1, 20, 79, 80)) for _ in range(4))
        kinds = tuple(t.rng.choice((0xFFFF, 0x0082, 0x00FF)) for _ in range(4))
    # the boss's own kind (+4): its bit 0x01 set on odd calls, so the last piece's clear shows
    work = _work(t, [(count, frac, hps, kinds), (0, 0.0, (0,) * 4, (0,) * 4), (0, 0.0, (0,) * 4, (0,) * 4)],
                 fields=[(4, '<H', 0xFFFF if k % 2 else 0x0083)])
    return [work, work + 0x9C]


# -- big_boss_draw ----------------------------------------------------------------------------------------------
# shallow: the matrix, the model and sprite draws need the display; each call is noted with its arguments
SIGS.update({'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'ip', 'njTranslate': 'pfff',
             'njRotateY': 'pi', 'njScale': 'pfff', 'point_to_field': 'pp', 'model_draw_nodes': 'iipp',
             'sprite_draw_here_z': 'fiib8i', 'hit_list_add': 'ip', 'boss_arm_draw': 'pp'})


def big_boss_draw(t):
    t.ret = None
    t.shallow = True
    k = _next()
    cb = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    cb[0x27] = 0 if k % 4 == 0 else 1                           # the core's flag 0x27: the draw is made only when set
    fields = [(4, '<H', 0x80 | ((k >> 2) & 1) << 1 | (k % 5 == 0)),   # the hit object's kind (bits 0x02 and 0x01)
              (0xC, '<H', 0 if (k >> 1) & 1 == 0 else t.rng.randint(1, 500)),   # its hit points
              (7, 'B', (0, 1, 2, 4, 8)[(k >> 3) % 5]),         # its flag bits (bit 0 alone counts: 0xF, not 0xE)
              (0x3E4, '<i', t.rng.randint(-0x8000, 0x8000)),    # its turn
              (0x8C, '<ff', (t.rng.uniform(-20, 20), t.rng.uniform(-20, 20))),
              (0x678, '<I', t.buf(0x40))]                       # its nodes
    return [_work(t, core=t.bytes(bytes(cb)), fields=fields)]


# -- big_boss_move ----------------------------------------------------------------------------------------------
def big_boss_move(t):
    t.ret = None
    k = _next()
    log = _Calls(t)
    log.replace(PIECE_SPAWN, 'cppff')
    log.replace(FUN_8C0BEB30, 'ipif')
    # polar_point gives the point it is asked for: three random floats (the same in both runs)
    log.replace(POLAR_POINT, 'fip', put=((1, [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-9, 9)))[0]
                                              for _ in range(3)]),))
    cb = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    struct.pack_into('<i', cb, 0x54, t.rng.randint(-3, 3))     # the core's speed (word +0x54)
    struct.pack_into('<i', cb, 0x10, t.rng.randint(-0x4000, 0x4000))
    arms = [(t.rng.randint(0, 4), t.rng.uniform(0.0, 1.5), tuple(t.rng.choice((0, 1, 40, 80)) for _ in range(4)),
             tuple(t.rng.choice((0x0082, 0xFFFF, 0x00FF)) for _ in range(4))) for _ in range(3)]
    fields = [(0x46, 'B', 1 if k % 3 else 0),                   # its flag: the pieces come out
              (0x48, '<H', 4 * t.rng.randint(0, 20) + (k % 4 == 1)),   # its timer (a multiple of 4 on most calls)
              (0x4E, '3B', tuple(t.rng.choice((0, 1)) for _ in range(3))),
              (0x84, '<f', t.rng.uniform(0.0, 9.0)),            # its radius
              (0x98, '<i', t.rng.randint(-0x8000, 0x8000))]     # its angle
    return [_work(t, arms=arms, core=t.bytes(bytes(cb)), fields=fields)]


# -- big_boss_arm_scale and its three model hooks ---------------------------------------------------------------
def _arm_scale(t):
    """the work with the three arms' fractions (random, from 0 to 1.5); njScale is a recorder noting its arguments"""
    fr = [t.rng.uniform(0.0, 1.5) for _ in range(3)]
    _Calls(t).replace(NJ_SCALE, 'pfff')
    return _work(t, arms=[(0, f, (0,) * 4, (0,) * 4) for f in fr])


def big_boss_arm_scale(t):
    t.ret = None
    k = _next()
    return [_arm_scale(t), k % 3]


def big_boss_arm_scale_0(t):
    t.ret = None
    _next()
    return [_arm_scale(t)]


def big_boss_arm_scale_1(t):
    t.ret = None
    _next()
    return [_arm_scale(t)]


def big_boss_arm_scale_2(t):
    t.ret = None
    _next()
    return [_arm_scale(t)]


# -- the six model hooks of the points: each makes its point (big_boss_point, deep) ----------------------------
def _point_hook(t):
    t.ret = None
    _next()
    return [_work(t)]


big_boss_point_0 = big_boss_point_1 = big_boss_point_2 = _point_hook
big_boss_point_3 = big_boss_point_4 = big_boss_point_5 = _point_hook


# -- big_boss_make ----------------------------------------------------------------------------------------------
TASK_CREATE = 0x8C079314
MODEL_NODES_OPEN = 0x8C07AC60
OBJ_MAKE = 0x8C08A3E8
BOSS_ARM_MAKE = 0x8C0BD188
DAT_8C174E18 = 0x8C174E18
NJ_SCALE = 0x8C05AB6C


def big_boss_make(t):
    """the work made (or not: task_create gives 0 on every fifth call), the stage's setting (600 or 800 hit points)"""
    t.ret = None
    k = _next()
    base = t.buf(0x18 + 0x6C4)                              # the task header (end at +0xC), then the work
    work = base + 0x18
    nodes = t.buf(0x14 * 11)                                # the model's nodes: the hooks are written here
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else work)
    c.replace(MODEL_NODES_OPEN, 'i>p', ret=nodes)
    c.replace(OBJ_MAKE, 'ppchhpp')
    c.replace(BOSS_ARM_MAKE, 'pp')
    t.poke8(DAT_8C174E18, k % 2)
    return [t.buf(0x380)]


# -- big_boss_update --------------------------------------------------------------------------------------------
STAGE_BAR_SET, TASK_END, BOSS_ARMS_MAKE, FUN_8C0BE554 = 0x8C08FF98, 0x8C079474, 0x8C0BD160, 0x8C0BE554
SND_MIDI_PLAY, SND_MIDI_STOP, SND_MIDI_VOL, SND_MIDI_MOVE = 0x8C07DD44, 0x8C07DE1C, 0x8C07DE7C, 0x8C07DE98
SND_SHOT_PLAY, SND_SHOT_STOP, SND_SHOT_FADE, SND_SHOT_MOVE = 0x8C07E1B0, 0x8C07E328, 0x8C07E3B4, 0x8C07E220
LBEAM_MAKE, BULLET_BURST_B = 0x8C0939E4, 0x8C08BE38
FLAG_6 = 0x8C1E7D50                                     # stage_state_q's flags byte 6
SHIPS = 0x8C1E7E88                                      # ships_q: the two ships' works (pointers)
# the state each of the 25 calls starts in (0 to 6), and the other values that pick its paths
ST = (0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 5, 6, 2, 3, 1, 2, 3, 4, 5, 6, 0, 2, 3, 7)
TIMERS = (200, 0x15E, 0x105, 0x1C3, 0x1A9, 0x433, 0x708, 5, 0x1C2, 0x104, 0x0FFF)


def _move_recorders(c):
    """the move's calls (big_boss_move runs inside the update): recorders, polar_point giving three random words"""
    c.replace(PIECE_SPAWN, 'cppff')
    c.replace(FUN_8C0BEB30, 'ipif')
    c.replace(POLAR_POINT, 'fi-', put=((1, [0x3F800000, 0x40000000, 0x40400000]),))   # &tmp: a stack address, not noted


def big_boss_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(STAGE_BAR_SET, 'p')
    c.replace(BOSS_ARMS_MAKE, 'p')
    c.replace(FUN_8C0BE554, 'pic')
    c.replace(SND_MIDI_PLAY, '-i>i', ret=1 + k % 3)
    c.replace(SND_SHOT_PLAY, '-i>i', ret=2)
    c.replace(SND_MIDI_STOP, 'c')
    c.replace(SND_SHOT_STOP, 'c')
    c.replace(SND_SHOT_FADE, 'ci')
    c.replace(SND_MIDI_VOL, 'cci')
    c.replace(SND_MIDI_MOVE, 'cp')
    c.replace(SND_SHOT_MOVE, 'cp')
    c.replace(LBEAM_MAKE, 'fccpppi-', mem=())
    c.replace(BULLET_BURST_B, '--iff', mem=((0, 3, 0, 4), (1, 3, 0, 4)))   # pos and vel: stack addresses, their words noted
    _move_recorders(c)
    t.poke8(DAT_8C174E18, k % 2)
    t.poke8(FLAG_6, t.rng.getrandbits(8))
    ships = [t.buf(0x80), t.buf(0x80)]
    t.poke32(SHIPS, ships[0])
    t.poke32(SHIPS + 4, ships[1])
    # the core: its task header (dying at +1), then its work (state +0x1C, byte +0x25, byte +0x58)
    cb = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x380))
    cb[0x18 + 0x1C] = 16 if k % 5 != 4 else 3
    cb[0x18 + 0x25] = 1 if k % 3 == 0 else 0
    cb[0x18 + 0x58] = 1 if k % 4 == 2 else 0
    cb[1] = 1 if k == 20 else 0                              # the header's dying: the task ends on call 21
    core = t.bytes(bytes(cb)) + 0x18
    st = ST[k]
    radius = 9.0 if k == 3 else (9.5, 4.0, -0.5, 0.25)[k % 4]      # call 4: exactly 9 (the fight's end, not past it)
    speed = 0.0 if k == 3 else (0.0, 0.02, 0.04, 0.034)[k % 4]
    arms = [((k + i) % 5, 0.0, (0, 0, 0, 0), (0x0082, 0xFFFF, 0x00FF, 0x0082)) for i in range(3)]
    lit = tuple(0x80 if (k >> i) & 1 else 0 for i in range(3))
    if k == 17:     # state 3, setting 1, timer 0x708, arm 2 with four pieces gone: its beam (lbeam_make's arguments)
        lit = (0x80, 0x80, 0x80)
    fields = [(0x0C, '<H', 0 if k % 4 != 1 else 3),          # its hit object's hit points (at +8 of it)
              (0x44, 'B', st), (0x45, 'B', k % 3), (0x46, 'B', k % 2), (0x47, 'B', (k >> 1) & 1),
              (0x48, '<H', 0x706 if k == 8 else TIMERS[k % len(TIMERS)]),   # call 9: state 3's last frame before 0x708
              (0x4A, 'B', k % 4), (0x4B, 'b', 2 if k % 2 else -1), (0x4C, 'b', 3 if k % 3 else -1),
              (0x4D, 'b', 1 if k % 5 else -1), (0x4E, '3B', lit),
              (0x84, '<f', radius), (0x88, '<f', speed),
              (0x98, '<i', t.rng.randint(-0x8000, 0x8000)), (0x3F0, 'B', k % 2)]
    return [_work(t, arms=arms, core=core, fields=fields)]

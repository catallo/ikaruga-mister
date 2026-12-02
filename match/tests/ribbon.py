"""tests for match/src/ribbon.c (tools/difftest.py; match/GUIDE.md says how they are written). A ribbon's work: 0x278
bytes with its task header before it. Shallow: the matrix calls, the hit list, the blend, the sprite and the draw
calls are noted with their arguments (the strip of corners is noted as its bytes, the same in both runs)."""
import random
import struct

from common import ARENA
from model import _Calls

CAM = 0x8C1E7E90
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njCalcPointEx': 'pp', 'njCalcScreen': 'ppp>i',
    'hit_list_add': 'ip', 'draw_blend': 'i', 'sprite_tex': 'ii>p', 'njDrawTexture2DExStart': 'i',
    'njDrawTexture2DExSetData': 'b768i', 'njDrawTexture2DExEnd': '',
}


def _ribbon(t, k):
    """a ribbon's work: its hit flag, culled flag, count, blend and colour from the run, its points, origin, width and
    step random"""
    f = t.rng.uniform
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x278))
    w[0] = 0xFF if k % 4 == 0 else t.rng.getrandbits(8)
    w[2] = 1 if k % 5 == 0 else 0
    w[0x33] = t.rng.choice((0, 1))
    w[5] = t.rng.choice((0, 1, 2, 3, 9, 15, 16, 17, 31, 40)) & 0xFF
    w[6] = t.rng.getrandbits(8)
    w[0x32] = t.rng.getrandbits(8)
    struct.pack_into('<3f', w, 0x18, f(-100, 100), f(-100, 100), f(-100, 100))
    for i in range(32):
        struct.pack_into('<3f', w, 0xF0 + 12 * i, f(-300, 300), f(-200, 200), f(-100, 100))
    struct.pack_into('<f', w, 0x270, f(0, 20))
    struct.pack_into('<f', w, 0x274, f(-2, 2))
    return w


def ribbon_draw(t):
    """a ribbon drawn: its camera distance set (CAM), the strip of corners noted"""
    t.shallow = True
    t.ret = None
    k = t.u32(0, 24)
    cam = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x20)))
    t.poke32(CAM, cam)
    t.poke32(cam + 8, t.rng.randint(-600, 600) & 0xFFFFFFFF)
    w = _ribbon(t, k)
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def _cam_poke(t):
    cam = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x20)))
    t.poke32(CAM, cam)
    t.poke32(cam + 8, t.rng.randint(-600, 600) & 0xFFFFFFFF)


def ribbon_make(t):
    """a ribbon made (deep: task_create and obj_init run as the game's): its team, its origin, step and width random"""
    t.ret = None
    _cam_poke(t)
    team = t.u32(0, 3)
    origin = t.floats(3, -100.0, 100.0)
    step = t.u32(0, 0xFFFF)
    width = t.f(0.0, 2.0)
    return [team, origin, step, width]


# ---- ribbon_update (8C0C8AFC): one call per case ----
# njCalcPointEx fills the step it is asked for with three chosen floats (a recorder with put)
STAGE_FLAGS, SHIPS = 0x8C1E7D50, 0x8C1E7E88
A = dict(piece_spawn=0x8C08C4F4, power_add=0x8C082D78, aim_player_index=0x8C094524, task_end=0x8C079474,
         njPushMatrixEx=0x8C05A460, njPopMatrixEx=0x8C05A2DC, njRotateZ=0x8C05AAD0, njCalcPointEx=0x8C03C5E4)


def _cases():
    c = []
    # the burst at the stage's flag, and the ways round it
    for fl in (0, 1):
        c.append(dict(burst=1, flags=fl))
        c.append(dict(burst=1, flags=fl, state=1, owner=-1))
    c.append(dict(burst=1, state=1))
    # waiting: its delay counts down, then its ship is picked
    for d in (1, 2, 5):
        c.append(dict(delay=d))
    for pick in (0, 1, 0xFF):
        c.append(dict(delay=1, pick=pick))
    # hit: by a ship's shot (power to its owner), by the wall (let go)
    for h in (1, 8, 9, 0x41, 0x80, 0x88, 0xFF):
        c.append(dict(delay=0, hit=h))
    for h in (0x80, 0x81):
        c.append(dict(delay=0, hit=h, pos=(0.0, 0.0)))
    # let go: inside and past each edge of the screen
    for pos in ((0.0, 0.0), (-30.5, 0.0), (30.5, 0.0), (0.0, -40.5), (0.0, 40.5), (-30.0, 40.0), (30.0, -40.0), (29.9, 39.9)):
        c.append(dict(delay=0, hit=0, target=-1, pos=pos))
    # its ship: either, too far gone (state 3 or more), or one whose flag 8 is set
    for tgt in (0, 1):
        for st in (0, 1, 2, 3, 9):
            for fl in (0, 8, 0x10):
                c.append(dict(delay=0, hit=0, target=tgt, ship_state=st, ship_flags=fl))
    # turning: its direction, its speed against the angle left
    for dirn in (0, 1, 2):
        for heading, aim in ((0, 0x1000), (0x1000, 0), (0, 0), (0x7000, -0x7000), (-0x7000, 0x7000), (0, 0x300), (0x300, 0),
                             (0, 0x2000), (0, -0x2000), (0, 0x2801), (0, 0x2800), (0, 0x2802), (0x100, 0x100 + 0xB0)):
            for turn in (0, 0xB0, 0x500, 0xF50, 0xF51, 0x1000, 0x2000):
                c.append(dict(delay=0, hit=0, target=-1, pos=(1.0, 2.0), dir=dirn, heading=heading, aim=aim, turn=turn))
    # its length of step
    for sp in (0.0, 0.1, 0.5, 0.8, 1.0, 2.2, 2.3, 3.0, 100.0):
        for aim in (0x1000, 0x7000):
            c.append(dict(delay=0, hit=0, target=-1, pos=(1.0, 2.0), heading=0, aim=aim, dir=1, turn=0x500, speed=sp))
    # the heading's turn at the end of its snap: the half of what is left, either way
    for aim in (0x20, -0x20, 0x21, -0x21, 1, -1):
        c.append(dict(delay=0, hit=0, target=-1, pos=(1.0, 2.0), heading=0, aim=aim, dir=1, turn=0x1000))
    # the angle left after the turn exactly at the limit (0x2800) and each side of it
    for aim in (0x3800, 0x3801, 0x37FF):
        c.append(dict(delay=0, hit=0, target=-1, pos=(1.0, 2.0), heading=0, aim=aim, dir=1, turn=0x1000))
    # ship flags with only a low bit set
    for fl in (1, 2, 4, 0x80, 9):
        c.append(dict(delay=0, hit=0, target=1, ship_state=0, ship_flags=fl))
    # the strip's length past the end of its growth
    for ln in (17, 20, 127):
        c.append(dict(state=0, len=ln, delay=0, hit=0, target=-1, pos=(1.0, 2.0)))
    # ended: the owner, the length, its flag; then fading: the alpha and the length
    for fl in (0, 1):
        for owner in (-1, 0, 1):
            for ln in (1, 2, 3, 16):
                c.append(dict(state=1, flags=fl, owner=owner, len=ln))
    for al in (0, 0x17, 0x18, 0x19, 0xFF):
        for ln in (0, 1, 2, 3, 15, 16):
            c.append(dict(state=2, alpha=al, len=ln))
    c.append(dict(state=3, alpha=0x30, len=5))
    # the strip: the length as it grows (to 16), the corners along the ring, the head
    for ln in (-1, 0, 1, 2, 3, 8, 14, 15, 16):
        for st in (0, 1, 2):
            c.append(dict(state=st, len=ln, delay=0, hit=0, target=-1, pos=(1.0, 2.0), alpha=0xFF, owner=-1,
                          head=(ln * 3 + st) & 15))
    for hd in range(16):
        c.append(dict(state=0, len=9, delay=0, hit=0, target=-1, pos=(1.0, 2.0), head=hd))
        c.append(dict(state=2, len=9, alpha=0xFF, head=hd))
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def ribbon_update(t):
    """one case per call: the ribbon's work set up from the case (the rest junk), the ships' work, the stage's flag;
    piece_spawn, power_add, aim_player_index, task_end and the matrix calls are recorders (njCalcPointEx gives a chosen step), atan2f, njSin, njCos and angle_diff are the game's"""
    t.ret = None
    o = CASES[_index(t, 'ribbon_update') % len(CASES)]
    rng = t.rng
    t.poke8(STAGE_FLAGS, 2 if o.get('burst') else rng.choice((0, 1, 4)))
    ships = []
    for k in range(2):
        b = bytearray(rng.getrandbits(8) for _ in range(0x70))
        b[3] = o.get('ship_state', rng.choice((0, 1, 2, 2, 3)))
        b[1] = o.get('ship_flags', rng.getrandbits(8) & ~8 if rng.random() < 0.8 else rng.getrandbits(8))
        struct.pack_into('<2f', b, 0x60, rng.uniform(-40, 40), rng.uniform(-50, 50))
        ships.append(t.bytes(bytes(b)))
    t.poke32(SHIPS, ships[0])
    t.poke32(SHIPS + 4, ships[1])
    c = _Calls(t)
    c.replace(A['piece_spawn'], 'cpb12ff', tag=1)
    c.replace(A['power_add'], 'cc', tag=2)
    c.replace(A['aim_player_index'], 'b12', ret=o.get('pick', rng.choice((0, 1, 0xFF))), tag=3)
    c.replace(A['task_end'], 'p', tag=4)
    c.replace(A['njPushMatrixEx'], '', tag=5)
    c.replace(A['njPopMatrixEx'], '', tag=6)
    c.replace(A['njRotateZ'], 'pi', tag=7)
    vel = list(struct.unpack('<3I', struct.pack('<3f', *[rng.uniform(-3.0, 3.0) for _ in range(3)])))
    c.replace(A['njCalcPointEx'], 'b12-', tag=8, put=((1, vel),))
    b = bytearray(rng.getrandbits(8) for _ in range(0x278))
    f = rng.uniform
    for off in range(0x70, 0xF0, 4):
        struct.pack_into('<f', b, off, f(-30, 30))
    for off in range(0xF0, 0x270, 4):
        struct.pack_into('<f', b, off, f(-300, 300))
    x, y = o.get('pos', (f(-35, 35), f(-45, 45)))
    struct.pack_into('<2f', b, 0x18, x, y)
    struct.pack_into('<f', b, 0x20, f(-300, 300))
    struct.pack_into('<3f', b, 0x24, f(-3, 3), f(-3, 3), f(-3, 3))
    b[0] = o.get('target', rng.choice((0xFF, 0, 1))) & 0xFF
    b[1] = o.get('dir', rng.randint(0, 2))
    b[2] = o.get('state', 0)
    b[3] = o.get('head', rng.randint(0, 255))
    b[4] = o.get('delay', rng.choice((0, 0, 1, 2, 10)))
    b[5] = o.get('len', rng.randint(0, 17)) & 0xFF
    b[6] = o.get('alpha', rng.getrandbits(8))
    b[7] = o.get('owner', rng.choice((-1, 0, 1))) & 0xFF
    b[0x32] = o.get('flags', rng.getrandbits(8))
    b[0x33] = o.get('hit', rng.choice((0, 0, 0, 1, 8, 0x80, 0x88)))
    struct.pack_into('<i', b, 8, o.get('turn', rng.randint(0, 0x1200)))
    struct.pack_into('<i', b, 0xC, o.get('heading', rng.randint(-0x10000, 0x10000)))
    struct.pack_into('<i', b, 0x10, o.get('aim', rng.randint(-0x10000, 0x10000)))
    struct.pack_into('<f', b, 0x14, o.get('speed', f(0.0, 3.0)))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


ribbon_update.calls = len(CASES)

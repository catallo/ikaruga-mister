"""tests for match/src/wheel_pellet.c (tools/difftest.py; match/GUIDE.md says how they are written). The ships (0x80 bytes,
their places at +0x60) and the camera (its int at +8) are built as absorb's are; the pellet's work (0x78 bytes, its task
header before it) is built here. Callees the pellet makes into the world (task_create, task_end, absorb, debris, the hit
list, the sprite draw) are recorders or shallow; the make's polar point and object set-up run for real."""
import struct

from model import _Calls

# the make's test: its flags test of the scale pointer (8C0BF004, the 'zero' side) is not reached: the scale is the address
# of a constant (DAT_8c0f6c04), never 0, so no input can take it
UNREACHED = {'wheel_pellet_make': 'the scale pointer is the address of a constant, never 0 (8C0BF004 is the 0 side)'}
SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
PLAY_MODE, G_FRAME, G_FRAME_RUN = 0x8C174E4C, 0x8C174E00, 0x8C174E04
STAGE_Q = 0x8C1E7D24
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
NJ_PUSH, NJ_POP, NJ_UNIT = 0x8C05A460, 0x8C05A2DC, 0x8C05D20C
AREA_PROBE = 0x8C08B1E4
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njUnitMatrix': 'i',
    'njTranslate': 'pfff', 'sprite_draw_here_z': 'fiipi', 'hit_list_add': 'ip', 'absorb_puff_one': 'p',
    'area_probe': 'p>i', 'debris_burst': 'p', 'wheel_pellet_near_ship': 'p>i',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _ships(t):
    """the two ships: 0x80 bytes each with the place (x, y, z) at +0x60; returns their places"""
    places = []
    for i in range(2):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x80))
        p = (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
        struct.pack_into('<3f', b, 0x60, *p)
        t.poke32(SHIPS + 4 * i, t.bytes(bytes(b)))
        places.append(p)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    return places


def _orb(t, pos, team=0, hp=1, margin=0.0, frame=0, count=0, depth=1.0, vel=(0.0, 0.0, 0.0), flag=0, dying=0):
    """an pellet's work (0x78 bytes) with its task header before it: returns its address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x78))
    struct.pack_into('<3f', b, 0x00, *pos)
    struct.pack_into('<f', b, 0x0C, depth)
    struct.pack_into('<3f', b, 0x10, *vel)
    struct.pack_into('<f', b, 0x1C, margin)
    b[0x22] = team
    b[0x23] = flag
    struct.pack_into('<H', b, 0x28, hp)
    b[0x60] = frame
    b[0x61] = count
    t.bytes(bytes(b))
    return addr + 0x18


# -- wheel_pellet_near_ship ------------------------------------------------------------------------------------------
def wheel_pellet_near_ship(t):
    t.ret = 'r0'
    k = _next()
    places = _ships(t)
    t.poke8(PLAY_MODE, (0, 1, 2, 3)[k % 4])
    s = (k // 4) % 2
    if k % 3 == 2:
        p = (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))
    else:
        d = t.rng.uniform(0.0, 9.0)
        a = t.rng.uniform(0.0, 6.28)
        p = (places[s][0] + d * (k % 5 - 2) / 2.0 + 0.001 * a, places[s][1] + d * 0.6)
    return [t.values(list(p))]


# -- wheel_pellet_draw -----------------------------------------------------------------------------------------------
def wheel_pellet_draw(t):
    t.shallow = True
    t.ret = None
    k = _next()
    places = _ships(t)
    t.poke8(PLAY_MODE, (1, 2, 3, 0)[k % 4])
    t.poke32(G_FRAME, t.u32(0, 1000))
    t.poke32(G_FRAME_RUN, t.u32(0, 1000))
    if (k // 4) % 2:
        t.poke32(G_FRAME, t.u32(0, 1000) | 1)
    else:
        t.poke32(G_FRAME, t.u32(0, 1000) & ~1)
    if k % 4 == 0:
        pos = (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    else:
        s = k % 2
        pos = (places[s][0] + t.rng.uniform(-3, 3), places[s][1] + t.rng.uniform(-3, 3), 0.0)
    if k % 5 == 4:
        pos = (t.rng.uniform(31, 60), pos[1], pos[2])
    if k % 7 == 3:
        pos = (pos[0], t.rng.uniform(41, 60), pos[2])
    team = (0, 1, 2, 3)[k % 4]
    return [_orb(t, pos, team=team, depth=t.rng.uniform(0.5, 2.0), frame=k % 4)]


# -- wheel_pellet_update ---------------------------------------------------------------------------------------------
def wheel_pellet_update(t):
    t.ret = None
    k = _next()
    _Calls(t).replace(TASK_END, 'p')
    _Calls(t).replace(AREA_PROBE, 'p', ret=1 if k % 3 == 0 else 0)
    _ships(t)
    t.shallow = True
    t.poke8(STAGE_Q + 0x2C, (0, 2, 0, 2)[(k // 2) % 4])
    pos = (t.rng.uniform(-29, 29), t.rng.uniform(-39, 39), 1.0)
    vel = (t.rng.uniform(-1.0, 1.0), t.rng.uniform(-1.0, 1.0), 0.0)
    if k % 6 == 5:
        pos = (t.rng.uniform(31, 60), 0.0, 0.0)
    margin = t.rng.uniform(0.0, 2.0)
    if k % 11 < 4:                                         # exactly on the view's edge (margin 0.5 is exact)
        margin = 0.5
        pos = ((-30.5, pos[1], 1.0), (30.5, pos[1], 1.0), (pos[0], -40.5, 1.0), (pos[0], 40.5, 1.0))[k % 11]
    hp = 0 if k % 7 == 6 else 1
    flag = 1 if k % 9 == 8 else 0
    return [_orb(t, pos, hp=hp, margin=margin, frame=k % 4, count=k % 2 + (k // 2) % 2 * 0,
                 vel=vel, flag=flag, dying=0)]


# -- wheel_pellet_make -----------------------------------------------------------------------------------------------
def wheel_pellet_make(t):
    t.ret = 'r0'
    k = _next()
    arm = t.buf(0x18 + 0x78)                               # the task header (its end at +0xC), then the pellet's work
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    _Calls(t).replace(NJ_PUSH, '')
    _Calls(t).replace(NJ_POP, '')
    _Calls(t).replace(NJ_UNIT, 'i')
    pos = [t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 0.0 if k % 3 == 0 else t.rng.uniform(-2, 2)]
    return [t.buf(0x40), (0x11, 0x22, 0)[k % 3], t.values(pos), t.u32(0, 0xFFFF), t.f(-2.0, 2.0)]

"""tests for match/src/fig8_arm.c (tools/difftest.py; match/GUIDE.md says how they are written). An arm bolt's work is 0x88
bytes with its task header (0x18) before it. The update: task_end, absorb_puff_one and debris_burst are recorders (their
arguments noted), njSin and njCos run as the game's. The draw is shallow: its matrix calls, its sprite and its hit list are
noted; the camera's distance and the frame counter are poked."""
import struct

from model import _Calls

CAM = 0x8C1E7E90
G_FRAME = 0x8C174E00
STAGE_FLAGS = 0x8C1E7D50            # stage_state_q + 0x2C: bit 1 ends the bolts
TASK_END, ABSORB_PUFF_ONE, DEBRIS_BURST = 0x8C079474, 0x8C090D34, 0x8C09093C
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'sprite_draw_here_z': 'fiipi',
        'hit_list_add': 'ip'}

_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25


def _arm(t, fields):
    """an arm's work (0x88 bytes of junk, then the fields (offset, format, values...) written), its header before it;
    returns the work's address"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x88))
    for off, fmt, *vals in fields:
        struct.pack_into(fmt, w, off, *vals)
    return t.bytes(bytes(0x18) + bytes(w)) + 0x18


def _motion(t):
    """the turning fields: a centre, an angle and a turn, a radius and the radius's growth"""
    r = t.rng
    return [(0x68, '<2f', r.uniform(-20, 20), r.uniform(-20, 20)), (0x70, '<i', r.randrange(0x10000)),
            (0x74, '<i', r.randrange(-0x400, 0x400)), (0x78, '<f', r.uniform(0, 30)),
            (0x7C, '<f', r.uniform(-1, 1)), (0x80, '<i', r.choice((0x10901, 0x10902, 0x11000)))]


# -- fig8_arm_update ------------------------------------------------------------------------------------------------
def fig8_arm_update(t):
    """an arm bolt's update: out of view (x or y past the box grown by its margin) ends it; absorbed (hp 0) ends it with a
    puff; hit (flag) or the stage's bit 1 ends it with debris; else it turns on, its frame up on every second tick.
    The counter's parity and the stage's other bits vary over the calls"""
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    c.replace(ABSORB_PUFF_ONE, 'p', tag=2)
    c.replace(DEBRIS_BURST, 'p', tag=3)
    r = t.rng
    m = r.uniform(0, 10)
    case = k % 6
    x = r.uniform(-30 - m + 1, 30 + m - 1)
    y = r.uniform(-40 - m + 1, 40 + m - 1)
    if case == 0:
        x = (1 if k % 2 else -1) * (31 + m + r.uniform(0.5, 20))
    elif case == 1:
        y = (1 if k % 4 < 2 else -1) * (41 + m + r.uniform(0.5, 20))
    hp = 0 if case == 2 else r.randrange(1, 0x10000)
    flag = 1 if case == 3 else 0
    t.poke8(STAGE_FLAGS, (2 if case == 4 else 0) | r.choice((0, 4, 8, 0x10)) | (4 if case == 5 and k > 12 else 0))
    fields = [(0x00, '<3f', x, y, r.uniform(-30, 30)), (0x1C, '<f', m), (0x28, '<H', hp),
              (0x23, '<B', flag), (0x22, '<B', r.randrange(256)), (0x61, '<B', k), (0x60, '<B', r.randrange(4))]
    fields += _motion(t) + [(0x10, '<2f', r.uniform(-20, 20), r.uniform(-20, 20))]
    return [_arm(t, fields)]


# -- fig8_arm_draw --------------------------------------------------------------------------------------------------
def fig8_arm_draw(t):
    """an arm bolt's draw, shallow: in view, its matrix, its sprite at its depth (flickering by side and frame) and its hit
    object listed; under radius 12.5 it is drawn only on the frames of its side's parity; out of view (past x or y, either
    way) nothing is drawn. The frame's parity and the side vary over the calls, as the radius does"""
    t.shallow = True
    t.ret = None
    k = _next()
    r = t.rng
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, r.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.poke32(G_FRAME, (r.randrange(1 << 15) << 1) | ((k >> 1) & 1))
    out = (k // 5) % 4 if k % 5 == 0 else -1     # -1: in view; 0: x past it, 1: x before it, 2: y past, 3: y before
    x = r.uniform(-25, 25)
    y = r.uniform(-35, 35)
    if out == 0:
        x = 45.0
    elif out == 1:
        x = -45.0
    elif out == 2:
        y = 45.0
    elif out == 3:
        y = -45.0
    # exactly on the view's edges (in view: the edges count as inside), one edge a call
    edge = {2: ('x', -30.0), 3: ('x', 30.0), 6: ('y', -40.0), 7: ('y', 40.0)}.get(k)
    if edge is not None:
        if edge[0] == 'x':
            x = edge[1]
        else:
            y = edge[1]
    radius = r.uniform(12.6, 30) if k % 3 == 0 else r.uniform(0, 12.4)
    fields = [(0x00, '<3f', x, y, r.uniform(-30, 30)),
              (0x0C, '<f', 1.0 + r.uniform(-0.002, 0.002)),
              (0x78, '<f', radius),
              (0x22, '<B', k & 1), (0x60, '<B', r.randrange(4)), (0x64, '<i', r.randrange(0x10000)),
              (0x80, '<i', r.choice((0x10900, 0x10A00)))]
    return [_arm(t, fields)]

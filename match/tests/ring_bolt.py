"""tests for match/src/ring_bolt.c (tools/difftest.py; match/GUIDE.md says how they are written). A bolt's work is 0x88
bytes with its task header (0x18) before it. The update's ends (task_end, absorb_puff_one, debris_burst) and its aim
(aim_angle) are recorders; polar_point and the matrix calls run as the game's. The draw is shallow (its sprites and its
hit list noted); make runs task_create, obj_init and polar_point as the game's (deep)."""
import struct

from model import _Calls

POLAR_POINT, TASK_CREATE, OBJ_INIT = 0x8C0796E0, 0x8C079314, 0x8C08A394
NJ_PUSH, NJ_POP = 0x8C05A460, 0x8C05A2DC

CAM = 0x8C1E7E90
G_FRAME = 0x8C174E00
STAGE_FLAGS = 0x8C1E7D50            # stage_state_q + 0x2C: bit 1 ends the bolts, bit 2 is not read here
TASK_END, ABSORB_PUFF_ONE, DEBRIS_BURST, AIM_ANGLE = 0x8C079474, 0x8C090D34, 0x8C09093C, 0x8C094550
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'sprite_draw_here_z': 'fiib8i',
        'sprite_draw_here': 'iib8i', 'hit_list_add': 'ip', 'task_create': 'ppii', 'obj_init': 'pchhpp',
        'polar_point': 'fip', 'aim_angle': 'ip', 'task_end': 'p', 'absorb_puff_one': 'p', 'debris_burst': 'p'}


def _polar(t, c):
    """polar_point recorded: it fills in the point it is given (three floats, the same in both runs)"""
    c.replace(POLAR_POINT, 'fip', put=[(1, [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-9, 9)))[0]
                                            for _ in range(3)])])

_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25


def _bolt(t, fields):
    """a bolt's work (0x88 bytes of junk, then the fields (offset, format, values...)), its header before it"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x88))
    for off, fmt, *vals in fields:
        struct.pack_into(fmt, w, off, *vals)
    return t.bytes(bytes(0x18) + bytes(w)) + 0x18


# -- ring_bolt_update -------------------------------------------------------------------------------------------------
def ring_bolt_update(t):
    """a bolt's update: 14 kinds over the calls: out of view (x or y), absorbed, hit, the stage's bit 1, and each state
    (state 0: the sprite grows, or slows to state 1 at a length under 0.1; state 1: aims and shrinks, or at size 0.15
    goes on; state 2: speeds up, clamped at its top; a state past 2 only moves) and the two paths of state 0 and 2"""
    t.ret = None
    k = _next()
    kind = k % 14
    r = t.rng
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    c.replace(ABSORB_PUFF_ONE, 'p', tag=2)
    c.replace(DEBRIS_BURST, 'p', tag=3)
    c.replace(AIM_ANGLE, 'ip', ret=r.randrange(0x10000), tag=4)
    _polar(t, c)
    m = r.uniform(0, 10)
    x = r.uniform(-25, 25)
    y = r.uniform(-35, 35)
    if kind == 0:
        x = (1 if k & 1 else -1) * (31 + m + r.uniform(0.5, 9))
    elif kind == 1:
        y = (1 if k & 2 else -1) * (41 + m + r.uniform(0.5, 9))
    state = {5: 0, 6: 0, 7: 0, 8: 1, 9: 1, 10: 2, 11: 2, 13: 2, 12: 3}.get(kind, r.randrange(4))
    t.poke8(STAGE_FLAGS, 2 if kind == 4 else r.choice((0, 1, 4, 8, 0x10)))
    size0 = {5: 0.7, 6: 0.7, 7: 0.3, 8: 0.1, 9: 0.5}.get(kind, r.uniform(0, 1))
    length = {5: 0.05, 6: 3.0, 10: 0.5, 11: 2.8, 13: 3.0}.get(kind, r.uniform(0, 4))
    top = {11: 3.0, 13: 3.0, 10: 3.0}.get(kind, r.uniform(1.0, 4.0))
    step = 0.5 if kind in (10, 11) else (-0.5 if kind == 13 else r.uniform(0.05, 0.5))
    fields = [(0x00, '<3f', x, y, r.uniform(-30, 30)), (0x0C, '<f', 1.0005), (0x1C, '<f', m),
              (0x28, '<H', 0 if kind == 2 else r.randrange(1, 0x10000)),
              (0x23, '<B', 1 if kind == 3 else 0), (0x22, '<B', r.randrange(256)),
              (0x60, '<2f', size0, r.uniform(0, 1)), (0x68, '<f', r.uniform(0, 1)), (0x6C, '<B', state),
              (0x70, '<i', r.randrange(0x10000)), (0x74, '<f', length), (0x78, '<f', top), (0x7C, '<f', step),
              (0x80, '<i', 0x10901), (0x84, '<i', 0x180001C)]
    fields += [(0x10, '<3f', r.uniform(-1, 1), r.uniform(-1, 1), 0.0)]
    return [_bolt(t, fields)]


# -- ring_bolt_draw -----------------------------------------------------------------------------------------------------
def ring_bolt_draw(t):
    """a bolt's draw, shallow: its matrix, its first sprite at its size (times the flicker) with its depth flickering by
    the team's parity and the frame, its second sprite at its spot, its hit object listed past state 0"""
    t.shallow = True
    t.ret = None
    k = _next()
    r = t.rng
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, r.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.poke32(G_FRAME, (r.randrange(1 << 15) << 1) | (k & 1))
    fields = [(0x00, '<3f', r.uniform(-25, 25), r.uniform(-35, 35), r.uniform(-30, 30)),
              (0x0C, '<f', 1.0005), (0x60, '<2f', r.uniform(0, 1), r.uniform(0, 1)), (0x68, '<f', r.uniform(0, 1)),
              (0x6C, '<B', k % 3), (0x70, '<i', r.randrange(0x10000)),
              (0x22, '<B', (k >> 1) & 1), (0x80, '<i', r.choice((0x810000, 0x800000))),
              (0x84, '<i', r.choice((0x180004, 0x180007)))]
    return [_bolt(t, fields)]


# -- ring_bolt_make -----------------------------------------------------------------------------------------------------
def ring_bolt_make(t):
    """the make: its task (the game's task_create, deep), its hit object (obj_init, deep: its team from the kind's
    parity, hp and power 1), its length (the float), top and step, its place and angle; the matrix push and pop are
    recorded, and polar_point (which needs the matrix) too: its velocity from the length and the angle's old value.
    The sprites follow the team (the flags and the second sprite's depend on its parity)"""
    t.ret = 'r0'
    c = _Calls(t)
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    _polar(t, c)
    kind = t.rng.choice((0x11, 0x22, t.u32(0, 0xFFFF)))
    return [t.f(-1, 1), t.f(-1, 1), t.f(-1, 1), kind, t.floats(2, -30, 30), t.u32(0, 0xFFFF)]

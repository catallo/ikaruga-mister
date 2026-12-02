"""tests for match/src/lamp_update.c (tools/difftest.py; match/GUIDE.md says how they are written). A lamp's work is
built here (its place, margin, velocity, hit object, frame, index, distance and speed). The four callees that end or
burst a lamp (task_end, absorb_puff_one, debris_burst) and the area probe are recorders (_Calls), so the probe's answer
is chosen per call. lamp_make's task_create is a recorder too (its work is a buffer, or 0 for no task); its polar_point,
matrix calls and obj_init run."""
import struct

from model import _Calls

STAGE_FLAGS = 0x8C1E7D50                       # stage_state_q +0x2C: bit 2 (0x2) stops the lamps
TASK_END, ABSORB, DEBRIS, AREA_PROBE = 0x8C079474, 0x8C090D34, 0x8C09093C, 0x8C08B1E4
TASK_CREATE, POLAR_POINT, OBJ_INIT = 0x8C079314, 0x8C0796E0, 0x8C08A394
NJ_PUSH, NJ_POP, NJ_UNIT = 0x8C05A460, 0x8C05A2DC, 0x8C05D20C
SIGS = {}
# lamp_make's sprite scale is the address DAT_8c0f377c, never 0: its 'no scale' store cannot run
UNREACHED = {'lamp_make': 'the sprite scale is always the address DAT_8c0f377c, never 0 (the scale 0 branch cannot be reached)'}
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _lamp(t, k):
    """a lamp's work (0x7C bytes, the 0x18-byte header before it): returns the work's address"""
    t.bytes(bytes(0x18))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    f = t.rng.uniform
    out = k % 6 == 0                                         # past the field's edge: the lamp ends
    struct.pack_into('<3f', b, 0x00, f(40, 45) if out else f(-25, 25), f(-35, 35), f(-2, 2))
    struct.pack_into('<f', b, 0x0C, f(-5, 5))
    struct.pack_into('<3f', b, 0x10, f(-3, 3), f(-3, 3), f(-1, 1))
    struct.pack_into('<f', b, 0x1C, t.rng.choice((0.0, 0.0, 2.0, -1.0)))
    edge = {7: (-30.0, None), 19: (30.0, None), 15: (None, -40.0), 23: (None, 40.0)}.get(k)
    if edge is not None:                                     # exactly on one of the field's edges (margin 0): not out
        struct.pack_into('<f', b, 0x1C, 0.0)
        if edge[0] is not None:
            struct.pack_into('<f', b, 0x00, edge[0])
        if edge[1] is not None:
            struct.pack_into('<f', b, 0x04, edge[1])
    b[0x22] = t.u32(0, 255)                                  # the team: its bit 0 the flicker's sign
    b[0x23] = 1 if k % 8 == 5 else 0                         # the hit object's flag: nonzero bursts the lamp
    struct.pack_into('<H', b, 0x28, 0 if k % 5 == 1 else t.u32(1, 500))   # its hit points (0: absorbed)
    struct.pack_into('<H', b, 0x2A, 800)
    b[0x60] = t.u32(0, 3)                                    # its index
    b[0x61] = t.u32(0, 255)                                  # its frame
    struct.pack_into('<i', b, 0x64, t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<I', b, 0x68, 0x10404)
    struct.pack_into('<I', b, 0x6C, t.rng.getrandbits(32))
    struct.pack_into('<I', b, 0x70, t.buf(8))
    if k % 4 == 2:                                           # near the 30 it bursts at
        struct.pack_into('<ff', b, 0x74, f(25, 29.5), f(3, 6))
    else:
        struct.pack_into('<ff', b, 0x74, f(-5, 10), f(-1, 2))
    return t.bytes(bytes(b))


def lamp_update(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(TASK_END, 'p', 0, 1)
    c.replace(ABSORB, 'p', 0, 2)
    c.replace(DEBRIS, 'p', 0, 3)
    c.replace(AREA_PROBE, 'p', 1 if k % 6 == 5 else 0, 4)
    t.poke8(STAGE_FLAGS, 2 if k % 7 == 3 else 0)
    return [_lamp(t, k)]


def lamp_make(t):
    t.ret = 'r0'
    k = _next()
    c = _Calls(t)
    team = t.u32(0, 3)
    work = t.buf(0x7C)
    c.replace(TASK_CREATE, 'ppii>p', work if k % 5 != 4 else 0, 5)     # no task for every fifth call
    c.replace(NJ_PUSH, '', 0, 6)
    c.replace(NJ_UNIT, 'p', 0, 7)
    c.replace(NJ_POP, '', 0, 8)
    # polar_point fills in the velocity (out, the second argument): three floats, the same in both runs
    vel = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-3, 3)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fip', 0, 9, put=[(1, vel)])
    # obj_init sets the hit object's team (+0x22, a byte: the word at 0)
    c.replace(OBJ_INIT, 'piiipp', 0, 10, put=[(0, [team << 16])])
    z = 0.0 if k % 3 == 0 else t.rng.uniform(-5, 5)
    pos = t.bytes(struct.pack('<3f', t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), z))
    return [team, pos, t.u32(0, 0xFFFF), t.f(0.5, 5.0)]

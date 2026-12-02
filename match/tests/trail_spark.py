"""tests for match/src/trail_spark.c (tools/difftest.py; match/GUIDE.md says how they are written). A trail spark is a
family A part's work (0x7C bytes) with its extra (two floats) at +0x78; a trail task's work is its spec copied (0x40
bytes) with its frame counter and left count. part_a_make and task_create are recorders (they note their arguments and
answer a work the test made, or 0); the sparks' step, the spark maker, the task's update (which runs the game's spark
maker and task_end) and the task maker run for real."""
import struct

from model import _Calls

PART_A_MAKE = 0x8C093ED4
TASK_CREATE = 0x8C079314
SIGS = {'part_a_make': 'pi>p', 'task_create': 'ppii>p', 'task_end': 'p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _extra(t):
    """a spark's extra: two floats (its speed gain a frame, x and y); returns its address"""
    return t.bytes(struct.pack('<2f', t.rng.uniform(-0.3, 0.3), t.rng.uniform(-0.3, 0.3)))


def _spark(t, culled, y, vel, rot=(0, 0)):
    """a family A part's work (0x7C bytes, junk where not set): culled, its place (x, y, z), speed (x, y, z), its
    angles, its extra at +0x78; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    b[0] = culled
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), y, t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x10, *vel)
    struct.pack_into('<2i', b, 0x20, *rot)
    struct.pack_into('<I', b, 0x78, _extra(t))
    return t.bytes(bytes(b))


# -- trail_spark_step --------------------------------------------------------------------------------------------
def trail_spark_step(t):
    t.ret = 'r0'
    k = _next()
    # height above 30 (not ended, even culled), under 30 and not culled (not ended), under 30 and culled (ends);
    # height below 0 (the speed x is pushed by the extra) and above it
    y, culled = ((40.0, 0), (10.0, 0), (10.0, 1), (-5.0, 0), (20.0, 0), (30.0, 1), (30.0, 0), (29.9, 1))[k % 8]
    vel = (t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-1, 1))
    return [_spark(t, culled, y, vel)]


# -- trail_spark_make --------------------------------------------------------------------------------------------
def trail_spark_make(t):
    t.ret = 'r0'
    k = _next()
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x44))
    struct.pack_into('<2f', spec, 0x18, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    struct.pack_into('<2f', spec, 0x20, t.rng.uniform(-0.3, 0.3), t.rng.uniform(-0.3, 0.3))
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x7C)))   # the part made (its extra set below)
    t.poke32(work + 0x78, _extra(t))
    c = _Calls(t)
    c.replace(PART_A_MAKE, 'pi>p', ret=0 if k % 4 == 3 else work, mem=[(0, 9, 0, 4)])
    return [t.bytes(bytes(spec))]


# -- trail_task_update -------------------------------------------------------------------------------------------
def trail_task_update(t):
    t.ret = None
    k = _next()
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x44))
    struct.pack_into('<2f', b, 0x00, t.rng.uniform(-30, 30), t.rng.uniform(-20, 20))
    struct.pack_into('<2f', b, 0x18, (1.0, -1.0, 0.0, 2.0)[k % 4], t.rng.uniform(-1, 1))
    struct.pack_into('<2f', b, 0x20, t.rng.uniform(-0.3, 0.3), t.rng.uniform(-0.3, 0.3))
    b[0x3F] = t.u32(0, 3)
    struct.pack_into('<H', b, 0x40, (0, 8, 16, 24, 3, 5, 9)[k % 7])   # the frame: every 8th with bit 8 or not
    struct.pack_into('<h', b, 0x42, (1, 2, 0, 1)[k % 4])
    work = t.bytes(bytes(0x18) + bytes(b)) + 0x18          # its task header (task_end writes it)
    part = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x7C)))
    t.poke32(part + 0x78, _extra(t))
    c = _Calls(t)
    c.replace(PART_A_MAKE, 'pi>p', ret=0 if k % 5 == 4 else part, mem=[(0, 9, 0, 4)])
    return [work]


# -- trail_task_make ---------------------------------------------------------------------------------------------
def trail_task_make(t):
    t.ret = 'r0'
    k = _next()
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    spec[0x3F] = (0, 1, 4, 255)[k % 4]
    work = t.buf(0x18 + 0x44) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else work)
    return [t.bytes(bytes(spec))]

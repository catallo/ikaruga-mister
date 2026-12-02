"""tests for match/src/tumble.c (tools/difftest.py; match/GUIDE.md says how they are written). A tumble task's work (0x48
bytes, its task header before it) and a tumbling part's work (0x78 bytes, its extra (0x10 bytes) at +0x74) are built here.
part_c_make and task_create are recorders (they note their arguments, the record's words, and answer a work the test made,
or 0). The part's step, the part maker, the task's update (rand16, __l_mods and task_end run for real) and the task maker
run as the game's code: every state, the pair's sides and the 18th pair are compared."""
import struct

from model import _Calls

PART_C_MAKE = 0x8C094414
# the frame counter starts at 0 and goes up by 2 a pair, so its mod 6 is 0, 2 or 4: the code for the others (an odd frame)
# has no instruction of its own that the game's compiler could leave out, and it uses registers the game never set
UNREACHED = {'tumble_task_update': 'the frame counter is even (0, up by 2): its mod 6 is 0, 2 or 4; the other case has no '
             'branch of its own, and would use registers the game leaves unset'}
TASK_CREATE = 0x8C079314
SIGS = {'part_c_make': 'pi>p', 'task_create': 'ppii>p', 'task_end': 'p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _part(t, culled, y, vel, state, side, count, counter):
    """a tumbling part's work (0x78 bytes; the extra at +0x74: side, count, counter, drift, fall); returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x78))
    b[0] = culled
    struct.pack_into('<3f', b, 4, t.rng.uniform(-3, 3), y, t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x10, *vel)
    struct.pack_into('<2i', b, 0x20, t.rng.randint(-0x4000, 0x4000), t.rng.randint(-0x4000, 0x4000))
    b[0x68] = state
    ex = bytearray(t.rng.getrandbits(8) for _ in range(0x10))
    ex[0] = side
    struct.pack_into('<H', ex, 2, counter)
    ex[4] = count
    struct.pack_into('<2f', ex, 8, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    struct.pack_into('<I', b, 0x74, t.bytes(bytes(ex)))
    return t.bytes(bytes(b))


# the step's cases, in turn (k % 22): each state with side 0 and 1, the phase ending or not; the culled ends; the two
# states the game never sets
_STEP_CASES = [(st, side, hit, 0, 40.0) for st in (0, 1, 2, 3) for side in (0, 1) for hit in (True, False)]
_STEP_CASES += [(st, 0, False, 1, 10.0) for st in (0, 1, 2, 3)] + [(4, 0, True, 0, 10.0), (5, 1, False, 0, -5.0)]


def tumble_part_step(t):
    t.ret = 'r0'
    k = _next()
    st, side, hit, culled, y = _STEP_CASES[k % len(_STEP_CASES)]
    count = t.rng.choice((2, 3, 5, 4))
    if st in (0, 2, 4, 5):
        counter = count - 1 if hit else 0
    else:
        counter = 7 if hit else 2
    vel = (t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), 0.0)
    return [_part(t, culled, y, vel, st, side, count, counter)]


def tumble_part_make(t):
    t.ret = 'r0'
    k = _next()
    rec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    rec[0x39] = (0, 1)[k % 2]
    rec[0x3A] = (1, 2, 5, 20)[k % 4]
    part = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x78)))
    t.poke32(part + 0x74, t.bytes(bytes(0x10)))
    c = _Calls(t)
    c.replace(PART_C_MAKE, 'pi>p', ret=0 if k % 5 == 4 else part, mem=[(0, 16, 0, 4)])
    return [t.bytes(bytes(rec))]


def _task(t, b):
    """a task's work: its header (0x18, before it) and the bytes b (0x48); returns the work's address"""
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def tumble_task_update(t):
    t.ret = None
    k = _next()
    state = (0, 0, 1, 1, 1, 2)[k % 6]
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x48))
    b[0] = state
    b[1] = (0x14, 11, 10)[k % 3]
    b[2] = k % 2
    struct.pack_into('<4f', b, 4, t.rng.uniform(-30, 30), 0.0, 0.0, 0.0)
    struct.pack_into('<H', b, 0x44, (299, 300, 0, 3)[k % 4] if state == 0 else (0, 0, 3)[k % 3])
    struct.pack_into('<H', b, 0x46, (0, 2, 4, 0x22)[k % 4])
    work = _task(t, b)
    part = t.bytes(bytes(0x78))
    t.poke32(part + 0x74, t.bytes(bytes(0x10)))
    c = _Calls(t)
    c.replace(PART_C_MAKE, 'pi>p', ret=0 if k % 7 == 6 else part, mem=[(0, 16, 0, 4)])
    return [work]


def tumble_task_make(t):
    t.ret = 'r0'
    k = _next()
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    work = _task(t, bytes(0x48))
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else work)
    return [t.bytes(bytes(spec))]

"""tests for match/src/fork.c (tools/difftest.py; match/GUIDE.md says how they are written). A fork is a family B part:
its work (header, 0x7C bytes, the room at +0x78 with the link) is built here. part_b_make is a recorder (it notes the
spec and the extra size, and answers a made work or 0); the control's task_create is a recorder too. The rest runs as
the game's code."""
import struct

from model import _Calls

PART_B_MAKE = 0x8C09419C
TASK_CREATE = 0x8C079314
SECTION = 0x8C1E7D39              # stage_state_q +0x15: the stage's section
_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case runs at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, b):
    """a task's work: its 0x18-byte header before it, then the bytes b; returns the work's address"""
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return hdr + 0x18


def _room(t, gen=0, parent=0):
    """a fork's link (12 bytes): its generation at +4 and its parent at +8; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(12))
    b[4] = gen
    struct.pack_into('<I', b, 8, parent)
    return t.bytes(bytes(b))


def _made(t):
    """a made family B work: 0x7C bytes of junk, its room at +0x78; returns its address"""
    room = _room(t)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<I', b, 0x78, room)
    return _work(t, bytes(b))


def _ctl(t, timer, count, cycle, lx, rx, lteam, rteam):
    """the fork control's work (0x88 bytes): its timer, count, cycle, and the two arms (the specs at +8 and +0x48)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x88))
    struct.pack_into('<HH', b, 0, timer, count)
    b[4] = 0
    b[5] = 1
    b[6] = cycle
    struct.pack_into('<3f', b, 8, lx, 42.5, 0.0)
    struct.pack_into('<3f', b, 0x48, rx, 42.5, 0.0)
    struct.pack_into('<2f', b, 0x20, -0.275, 0.0)
    struct.pack_into('<2f', b, 0x60, 0.275, 0.0)
    b[0x40] = lteam
    b[0x41] = 0
    b[0x80] = rteam
    b[0x81] = 0
    return _work(t, bytes(b))


def _spec_mem():
    """what the recorder notes of a spec: the place, the angles, the velocity, the team and generation (not the pads)"""
    return [(0, 3, 0, 4), (0, 3, 0xC, 4), (0, 2, 0x18, 4), (0, 1, 0x38, 0, 'b'), (0, 1, 0x39, 0, 'b')]


def _part_b_make(t, made):
    c = _Calls(t)
    c.replace(PART_B_MAKE, '-i>p', ret=made, tag=1, mem=_spec_mem())   # the spec's place: its words are noted below
    return c


def _part(t, gen, team, parent, vx, pos):
    """a fork that is hit (its work): its place, its velocity, its hit team (bit 0), its link (gen, parent)"""
    room = _room(t, gen, parent)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<3f', b, 4, *pos)
    struct.pack_into('<3f', b, 0x10, vx, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    struct.pack_into('<3i', b, 0x1C, t.rng.getrandbits(16), 0x4000, 0x8000)
    b[0x2A] = team
    struct.pack_into('<I', b, 0x78, room)
    return _work(t, bytes(b))


def fork_split(t):
    """a fork that runs out of hit points: its parent (the control, or none), its generation (0 to 3), its team bit,
    its velocity (either sign, or 0), its place; the forks made are the recorder's (or none)"""
    n = _next()
    parent = _work(t, bytes(t.rng.getrandbits(8) for _ in range(0x88))) if n % 3 else 0
    gen = (0, 1, 2, 3)[n % 4]
    team = (0, 1)[(n // 2) % 2]
    vx = (0.0, 2.5, -3.0, 6.0)[(n // 3) % 4]
    pos = (t.rng.uniform(-30, 30), 20.0, 3.0)
    _part_b_make(t, _made(t) if n % 5 else 0)
    return [_part(t, gen, team, parent, vx, pos)]


def fork_make(t):
    """a spec of a fork (its place, angles, velocity, team and generation) and its parent (or none); part_b_make
    answers a made work or 0"""
    n = _next()
    parent = _work(t, bytes(0x88)) if n % 2 else 0
    _part_b_make(t, _made(t) if n % 3 else 0)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x3C))
    struct.pack_into('<3f', b, 0, *(t.rng.uniform(-40, 40) for _ in range(3)))
    struct.pack_into('<3i', b, 0xC, *(t.rng.getrandbits(16) for _ in range(3)))
    struct.pack_into('<2f', b, 0x18, t.rng.uniform(-3, 3), t.rng.choice((0.15, 0.0, -0.275)))
    b[0x38] = (0, 1)[n % 2]
    b[0x39] = (0, 1, 2, 0)[(n // 2) % 4]
    return [t.bytes(bytes(b)), parent]


# (section, timer, cycle, count, left x, right x, left team, right team, a fork made): the cases the control runs through
CTL_CASES = [
    (0, 0, 2, 0, 18.5, 0.0, 0, 1, 1),        # even cycle: the left arm's x wraps past 18.75
    (0, 0, 1, 0, 0.0, -18.5, 1, 0, 1),       # odd cycle: the right arm's x wraps past -18.75
    (0, 0, 4, 3, 0.0, 0.0, 0, 1, 0),         # even, no wrap, no fork made
    (0, 0, 3, 3, 11.0, 11.0, 1, 1, 1),       # odd, the right arm's x stays in
    (0, 3, 5, 9, 0.0, 0.0, 0, 0, 1),         # the timer counts down
    (2, 0, 2, 0, 0.0, 0.0, 0, 1, 1),         # the section is 2: ends
    (0, 0, 12, 30, 0.0, 0.0, 1, 0, 1),       # cycle 13 with 30 forks: no flip
    (0, 0, 12, 2, 0.0, 0.0, 0, 1, 1),        # cycle 13 with fewer than 8 forks: the arms' teams flip, cycle 0
    (0, 0, 23, 30, 0.0, 0.0, 1, 1, 0),       # cycle 24: flip
    (0, 0, 24, 30, 0.0, 0.0, 0, 0, 1),       # cycle 25 (past 24) with 30 forks: no flip
    (0, 1, 0, 0, -18.75, 18.75, 0, 1, 0),    # the timer about to run out
    (0, 0, 0, 7, 12.0, -12.0, 0, 1, 1),      # cycle 1, both arms about to wrap
    (0, 0, 9, 1, 11.4, -11.4, 1, 0, 1),      # cycle 10 at the edge of the wrap
    (0, 0, 6, 12, 18.0, -18.0, 1, 1, 0),
    (0, 2, 7, 5, 0.0, 0.0, 0, 0, 1),
    (0, 0, 10, 8, -3.0, 3.0, 1, 0, 0),
    (0, 0, 11, 8, 17.0, -17.0, 0, 1, 1),
    (0, 0, 13, 3, 0.0, 0.0, 0, 0, 1),
    (0, 0, 15, 2, 0.0, 0.0, 1, 1, 0),
    (0, 0, 20, 1, 0.0, 0.0, 0, 1, 1),
    (0, 0, 21, 4, 0.0, 0.0, 1, 0, 1),
    (0, 0, 22, 6, 0.0, 0.0, 0, 0, 0),
    (0, 5, 0, 0, 0.0, 0.0, 1, 1, 1),
    (0, 0, 8, 0, 9.0, -9.0, 0, 1, 1),
    (0, 0, 2, 2, 0.0, 0.0, 1, 0, 0),
]


def fork_ctl_update(t):
    """the fork control: its stage section (2 ends it), its timer, its cycle (13 and up waits for fewer than 8 forks,
    or the cycle 24), its arms' places (at the wrap or not) and teams, a fork made or not"""
    n = _next()
    section, timer, cycle, count, lx, rx, lteam, rteam, made = CTL_CASES[n - 1]
    t.poke8(SECTION, section)
    _part_b_make(t, _made(t) if made else 0)
    return [_ctl(t, timer, count, cycle, lx, rx, lteam, rteam)]


def fork_ctl_make(t):
    """the control's work: task_create answers the work (its bytes junk) or 0"""
    base = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x88)))
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=(base + 0x18) if t.u32(0, 1) else 0, tag=2)
    t.ret = None
    return []

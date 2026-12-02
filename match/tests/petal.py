"""tests for match/src/petal.c (tools/difftest.py; match/GUIDE.md says how they are written). A petal's work, its hub
(with its header: the hub's task is dying on some calls) and the owner (the ring's: its level, its on and done flags,
its place) are built here. The task calls, the bullets, the motion and the area add are recorders (_Calls) that note
their arguments; the matrix calls of the draw are shallow (noted, not run); the cosine, the polar point, the box and
the area rotation run deep."""
import struct

from model import _Calls
from common import ARENA

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
BULLET_BURST = 0x8C08BE38
AREA_ADD = 0x8C08B0A4
MOTION_STEP = 0x8C07CC64
POLAR_POINT = 0x8C0796E0                                      # polar_point needs the matrix: recorded (gun.py does so too)
DAT_ON = 0x8C174E18                                           # the game's flag (motion state 1 waits for it)
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'ip', 'njTranslate': 'ifff',
    'model_draw_motion': 'fiii',
}
_CALLS = [0]


def _f(x):
    """a float as the 32-bit word the game holds"""
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _polar(c, t):
    """polar_point replaced: it writes the point the game's would (its own test is the matrix's)"""
    c.replace(POLAR_POINT, 'fi-', put=((1, [_f(t.rng.uniform(-40, 40)) for _ in range(3)]),))


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, n, dying=0, fields=()):
    """a task's work: its 0x18-byte header before it (dying at +1), n bytes of junk with the fields (offset, format,
    values) packed in; returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _owner(t, reach, on, done):
    """the ring's owner: its level (+5), on (+0x14), done (+0x34), its angles (+0x1C, +0x20), its place (+0x54)"""
    return _work(t, 0x60, fields=[(0x05, '<B', (reach,)), (0x14, '<B', (on,)), (0x34, '<B', (done,)),
                                  (0x1C, '<i', (t.rng.randint(-0x8000, 0x7FFF),)),
                                  (0x20, '<i', (t.rng.randint(-0x8000, 0x7FFF),)),
                                  (0x54, '<3f', tuple(t.rng.uniform(-30, 30) for _ in range(3)))])


def _hub(t, owner, angle, dying=0):
    """a hub: its owner (+0), its angle (+0xC)"""
    return _work(t, 0x60, dying, fields=[(0x00, '<I', (owner,)), (0x0C, '<i', (angle,))])


def _petal(t, hub, state, phase, speed, frm, to, base, radius):
    """a petal's work (0x6C bytes) with its fields; its box (count 4, its points at +0x34) is set up as box_init
    leaves it, so area_rotate has real points"""
    hdr = bytearray(0x18)
    work = t.bytes(bytes(hdr)) + 0x18                  # the body follows the header in the arena
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x6C))
    fields = [
        (0x00, '<I', (hub,)), (0x04, '<B', (state,)), (0x08, '<i', (phase,)), (0x0C, '<i', (speed,)),
        (0x10, '<f', (t.rng.choice((0.0, 0.0, 3.0)),)), (0x14, '<f', (frm,)),
        (0x18, '<f', (t.rng.uniform(0, 5),)), (0x1C, '<f', (to,)), (0x20, '<f', (radius,)),
        (0x24, '<f', (base,)), (0x28, '<3f', tuple(t.rng.uniform(-40, 40) for _ in range(3))),
        (0x34, '<8f', tuple(t.rng.uniform(-20, 20) for _ in range(8))),
        (0x54, '<HH', (0, 4)), (0x68, '<I', (work + 0x34,))]
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return work


# -- petal_move -------------------------------------------------------------------------------------------------
def petal_move(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    _polar(c, t)
    owner = _owner(t, 5, 0, 0)
    hub = _hub(t, owner, t.rng.randint(-0x8000, 0x7FFF))
    return [_petal(t, hub, 0, 0, 0, 1.0, 1.0, 1.0, t.rng.uniform(-20, 60) if k % 3 else 0.0)]


# -- petal_draw -------------------------------------------------------------------------------------------------
def petal_draw(t):
    t.ret = None
    t.shallow = True
    owner = _owner(t, 5, 0, 0)
    hub = _hub(t, owner, 0)
    return [_petal(t, hub, 0, 0, 0, 0.0, 0.0, 0.0, t.rng.uniform(-60, 60))]


# -- petal_make -------------------------------------------------------------------------------------------------
def petal_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(0x6C)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm)
    _polar(c, t)
    owner = _owner(t, 5, 0, 0)
    hub = _hub(t, owner, t.rng.randint(-0x8000, 0x7FFF))
    return [hub, t.f(-50, 50), t.f(-50, 50)]


# -- petal_update -----------------------------------------------------------------------------------------------
def petal_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    _polar(c, t)
    c.replace(BULLET_BURST, 'p-iff')
    c.replace(AREA_ADD, 'pp')
    c.replace(MOTION_STEP, 'iiipf', ret=k % 3 == 0)
    t.poke8(DAT_ON, 1 if k % 3 != 1 else 0)                    # the game's flag, read by state 1
    reach = (3, 9, 5, 11, 1, 7, 10, 200)[k % 8]                 # the owner's level: its speed and state 1's test
    owner = _owner(t, reach, k % 2, 1 if k % 8 == 6 else 0)
    hub = _hub(t, owner, t.rng.randint(-0x8000, 0x7FFF), dying=1 if k % 8 == 7 else 0)
    # (state, phase, speed): state 0 below and past the half turn, 1 waiting, 2 with a low and a high speed, 3 none
    state, phase, speed = ((0, 0x0, 0), (0, 0x7E00, 0), (0, 0x7F80, 0), (1, 0, 0), (2, 0, 0x10), (2, 0, 0x100),
                           (3, 0, 0))[k % 7]
    return [_petal(t, hub, state, phase, speed, t.rng.uniform(-20, 40), t.rng.uniform(-20, 40),
                   t.rng.uniform(-20, 40), t.rng.uniform(-20, 40))]

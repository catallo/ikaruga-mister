"""tests for match/src/zap_part.c (tools/difftest.py; match/GUIDE.md says how they are written). The part makers' work
is made here (a part's work with its extra room) and handed back by a recorder (_Calls) for task_create, part_b_make
and part_setup, which note their arguments; the sway step runs as the game's (njCos is the game's own)."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
PART_SETUP = 0x8C093C5C
PART_B_MAKE = 0x8C09419C
SIGS = {'task_create': 'ppii>p', 'part_setup': 'ppiii', 'part_b_make': 'pi>p'}
UNREACHED = {}


def _part(t, extra):
    """a family B part's work (0x7C bytes, junk) with its extra room made: its pointer at +0x78. Returns its address"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<I', w, 0x78, t.buf(extra))
    return t.bytes(bytes(w))


def _src(t):
    """a stage spec (0x40 bytes): the kind bytes at 0x39 and 0x3A, the floats at 0x18 and 0x1C, a pointer at 0x18"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<2f', b, 0x18, t.rng.uniform(-40, 40), t.rng.uniform(-40, 40))
    b[0x39] = t.rng.choice((0, 1, 2, 0x80))
    b[0x3A] = t.rng.choice((0, 5, 0x20, 0xFF))
    return t.bytes(bytes(b))


# -- zap_part_make ----------------------------------------------------------------------------------------------
def zap_part_make(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else t.buf(0x7C), tag=1)
    c.replace(PART_SETUP, 'ppiii', tag=2)
    return [_src(t)]


# -- zap_fade_make ----------------------------------------------------------------------------------------------
def zap_fade_make(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi>p', ret=0 if k % 6 == 5 else _part(t, 2), tag=1)
    return [_src(t)]


# -- zap_sway_make ----------------------------------------------------------------------------------------------
def zap_sway_make(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi>p', ret=0 if k % 6 == 5 else _part(t, 20), tag=1)
    return [_src(t)]


# -- zap_sway_step ----------------------------------------------------------------------------------------------
def zap_sway_step(t):
    """k: its count (2 on k % 3 == 2: it waits and counts down); its culled byte (1 on k % 4 == 3: it ends if its
    count is 0); its angle (past 0x8000 on k % 5 == 0, 0x7FFF on k % 5 == 1); its speed (0, 0x100, 0x1FF, 0x200)"""
    t.ret = 'r0'
    k = _next()
    count = 2 if k % 3 == 2 else 0
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    w[0] = 1 if (k % 4 == 3 and count == 0) else 0
    struct.pack_into('<3f', w, 4, t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), 0.0)
    struct.pack_into('<3f', w, 0x10, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), 0.0)
    fx = bytearray(t.rng.getrandbits(8) for _ in range(20))
    struct.pack_into('<H', fx, 0, count)
    struct.pack_into('<2f', fx, 4, t.rng.uniform(-30, 30), t.rng.uniform(-60, 60))
    angle = t.rng.randint(0x8000, 0x9000) if k % 5 == 0 else (0x7FFF if k % 5 == 1 else t.rng.randint(0, 0x6000))
    struct.pack_into('<2i', fx, 12, (0, 0x100, 0x1FF, 0x200)[k % 4], angle)     # 0x1FF and 0x7FFF: the boundaries
    struct.pack_into('<I', w, 0x78, t.bytes(bytes(fx)))
    return [t.bytes(bytes(w))]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


_CALLS = [0]

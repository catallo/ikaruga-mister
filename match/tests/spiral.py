"""tests for match/src/spiral.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {'njSin': 'i>f', 'njCos': 'i>f'}

from model import _Calls

PART_B_MAKE = 0x8C09419C


def spiral_point(t):
    rng = t.rng
    path = bytearray(rng.getrandbits(8) for _ in range(0x1C))       # the path struct, junk round its fields
    struct.pack_into('<IffIf', path, 8, t.u32(0, 0xFFFFFFFF), rng.uniform(-40, 40), rng.uniform(-40, 40),
                     t.u32(0, 0xFFFFFFFF), rng.choice((0.0, 1.0, 34.5, rng.uniform(-50, 50))))
    o = t.bytes(bytes(path))
    work = bytearray(rng.getrandbits(8) for _ in range(0x80))      # the work: its place is written
    struct.pack_into('<I', work, 0x78, o)
    t.ret = None
    return [t.bytes(bytes(work))]


def spiral_make(t):
    c = _Calls(t)
    rng = t.rng
    src = t.floats(3, -40.0, 40.0)
    path = t.bytes(bytes(rng.getrandbits(8) for _ in range(0x20)))
    w = bytearray(rng.getrandbits(8) for _ in range(0x80))
    struct.pack_into('<I', w, 0x78, path)
    work = t.bytes(bytes(w)) if t.u32(0, 3) else 0           # three calls in four there is room
    c.replace(PART_B_MAKE, 'pi', work, mem=[(0, 16, 0, 4)])     # the spec's 64 bytes, as words
    t.ret = None
    return [t.u32(0, 1), src, t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFF)]


WISP_AIM_A = 0x8C091748
_CALLS = [0]


def _next():
    """which of the 25 calls this is, so each case comes up (the cases are chosen by it, not by the numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def spiral_update(t):
    """a spiral arm's update, ten cases in turn: state 0 with the path's z at zero (the counter ends at 0x80; a
    wisp every 8 steps, the path's second phase; the source's byte moves the arm to its fall), state 0 with z set,
    state 1 falling (speed under and over 0.5), state 1 ended by the arm's byte, and state 2"""
    c = _Calls(t)
    rng = t.rng
    f = rng.uniform
    case = _next() % 10
    c.replace(WISP_AIM_A, 'ipfi', tag=1)
    state = (0, 0, 0, 0, 0, 0, 1, 1, 1, 2)[case]
    k = rng.randint(0, 10)
    path = bytearray(rng.getrandbits(8) for _ in range(0x20))
    path[0] = (0, 0, 1, 1, 1, rng.randrange(2), rng.randrange(2), rng.randrange(2), rng.randrange(2),
               rng.randrange(2))[case]
    counter = (0x7F, rng.randint(0, 60), 8 * k, 8 * k + 3, 8 * k, rng.randint(0, 200), rng.randint(0, 200),
               rng.randint(0, 200), rng.randint(0, 200), rng.randint(0, 200))[case]
    struct.pack_into('<H', path, 2, counter)
    path[1] = (rng.randrange(2), rng.randrange(2), 2, rng.randrange(2), 0, rng.randrange(2), rng.randrange(2),
               rng.randrange(2), rng.randrange(2), rng.randrange(2))[case]
    struct.pack_into('<ifff', path, 8, rng.randint(-0x8000, 0x8000), f(-40, 40), f(-40, 40),
                     f(0.5, 9) if case in (5, 9) else 0.0)
    struct.pack_into('<f', path, 0x18, rng.choice((12.0, f(0, 20))))
    struct.pack_into('<f', path, 0x1C, (0.3, 0.7, 0.0)[case - 6] if case in (6, 7) else f(0, 0.6))
    hdr = bytearray(rng.getrandbits(8) for _ in range(0x28))          # the source: its header, then its place
    hdr[1] = rng.randrange(1, 256) if case == 1 else 0                 # its byte at -0x17
    struct.pack_into('<3f', hdr, 0x1C, f(-40, 40), f(-40, 40), f(-40, 40))
    struct.pack_into('<I', path, 4, t.bytes(bytes(hdr)) + 0x18)
    o = t.bytes(bytes(path))
    w = bytearray(rng.getrandbits(8) for _ in range(0x80))
    w[0x68] = state
    w[0] = 1 if case == 8 else 0
    w[0x2a] = (rng.getrandbits(8) & 0xFE) | rng.randrange(2)
    struct.pack_into('<ff', w, 4, f(-40, 40), f(-40, 40))
    struct.pack_into('<I', w, 0x78, o)
    t.ret = 'r0'
    return [t.bytes(bytes(w))]

"""tests for match/src/rotor.c (tools/difftest.py; match/GUIDE.md says how they are written). The rotor's work is built
here (its header and 0x154 bytes). rotor_draw runs shallow: its matrix calls and model draws are noted (the camera's
distance is poked). rotor_make's task_create is a recorder (it answers the made work or 0)."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
G_FRAME_RUN = 0x8C174E04
CAM = 0x8C1E7E90
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njRotateX': 'ii', 'njRotateY': 'ii', 'njRotateZ': 'ii',
        'njTranslate': 'ifff', 'njGetMatrix': 'p', 'njScale': 'ifff', 'njSetMatrix': 'ip', 'model_draw': 'ii>i',
        'task_create': 'ppii>p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case runs at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, b, dying=0):
    """a task's work: its 0x18-byte header (its dying byte set) before it, then the bytes b; returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    t.bytes(bytes(b))
    return addr + 0x18


def _rotor(t, fade=0, alpha=0.5, sub=3, go=0, base=0x1234, spin=0x100, dying=0):
    """a rotor's work (0x154 bytes of junk with its fields set)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x154))
    b[4] = 0
    struct.pack_into('<2f', b, 8, alpha, 3.5)
    b[0x14] = go
    struct.pack_into('<3i', b, 0x1C, spin, base, t.rng.getrandbits(16))
    struct.pack_into('<3i', b, 0x28, *(t.rng.randint(-3, 3) for _ in range(3)))
    b[0x34] = fade
    b[0x35] = sub
    struct.pack_into('<3i', b, 0x48, t.rng.getrandbits(16), t.rng.getrandbits(16), t.rng.getrandbits(16))
    struct.pack_into('<3f', b, 0x54, *(t.rng.uniform(-40, 40) for _ in range(3)))
    return _work(t, bytes(b), dying)


def _camera(t):
    """the stage camera's work: its distance (an integer at +8) is what the rotor's place is drawn less"""
    c = bytearray(0x20)
    struct.pack_into('<i', c, 8, 0x1000)
    t.poke32(CAM, t.bytes(bytes(c)))


def rotor_make(t):
    """the rotor is made by task_create (its answer: the work or 0)"""
    base = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x154)))
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=(base + 0x18) if t.u32(0, 1) else 0, tag=1)
    t.ret = None
    return []


def rotor_draw(t):
    """the rotor's draw, shallow: fading or not, its alpha under 1 or not, its sub-model drawn (under 16) or not"""
    n = _next()
    _camera(t)
    w = _rotor(t, fade=n % 2, alpha=(0.5, 1.5, 0.99)[n % 3], sub=(3, 20)[(n // 2) % 2])
    t.shallow = True
    t.ret = None
    return [w]


def rotor_settle(t):
    """the rotor's recoil counters (below, at and above 0) on an even or odd frame"""
    n = _next()
    t.poke32(G_FRAME_RUN, n % 2)
    w = _rotor(t)
    b = bytearray(t.mem[w - 0x8CD00000:w - 0x8CD00000 + 0x154])
    struct.pack_into('<3i', b, 0x28, (n % 5) - 2, ((n // 5) % 5) - 2, ((n // 2) % 5) - 2)
    t.mem[w - 0x8CD00000:w - 0x8CD00000 + 0x154] = bytes(b)
    t.ret = None
    return [w]

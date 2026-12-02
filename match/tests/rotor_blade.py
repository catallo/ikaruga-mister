"""tests for match/src/rotor_blade.c (tools/difftest.py; match/GUIDE.md says how they are written). A blade's work (0x60
bytes, its header before it) points at its rotor's work (its header's dying byte is set in some calls). The pieces the
blade makes (FUN_8c0b5794) are recorders; the draw is shallow."""
import struct

from model import _Calls

MAKE_PIECE = 0x8C0B5794
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njRotateY': 'ii', 'njSetMatrix': 'ip', 'njGetMatrix': 'p',
        'njTranslate': 'ifff', 'njScale': 'ifff', 'model_draw': 'ii>i'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case runs at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, b, dying=0):
    """a task's work: its 0x18-byte header (its dying byte) before it, then the bytes b; returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    t.bytes(bytes(b))
    return addr + 0x18


def _rotor(t, go, fade, dying, base, size):
    """a rotor's work: its go and fade bytes, its base angle, its scale (the header's dying byte is the rotor's)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x154))
    b[0x14] = go
    b[0x34] = fade
    struct.pack_into('<i', b, 0x20, base)
    struct.pack_into('<f', b, 0xC, size)
    return _work(t, bytes(b), dying)


def _blade(t, rotor, state, variant, offset):
    """a blade's work (0x60 bytes): its rotor, its state, its variant, its offset"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x60))
    struct.pack_into('<I', b, 0, rotor)
    b[4] = state
    b[5] = variant
    struct.pack_into('<i', b, 8, offset)
    return _work(t, bytes(b))


# (dying, state, go, fade, variant) of the cases the blade runs through: each state, each variant, the rotor going and
# fading, the rotor's own dying
UPDATE_CASES = [
    (1, 0, 1, 0, 0), (0, 0, 0, 0, 0), (0, 0, 1, 0, 0), (0, 0, 1, 0, 1), (0, 0, 1, 0, 2), (0, 1, 0, 0, 0),
    (0, 1, 0, 1, 0), (0, 2, 0, 0, 0), (0, 3, 0, 0, 0), (0, 0, 1, 1, 1), (0, 1, 1, 1, 0), (0, 2, 1, 1, 0),
    (0, 3, 1, 1, 1), (0, 0, 0, 1, 2), (0, 1, 0, 0, 1), (0, 1, 1, 0, 0), (0, 2, 0, 1, 2), (1, 2, 1, 1, 1),
    (0, 0, 1, 0, 1), (0, 1, 0, 1, 1), (0, 3, 0, 1, 0), (0, 2, 1, 0, 2), (0, 0, 1, 1, 0), (1, 0, 0, 0, 1),
    (0, 1, 1, 0, 2),
]


def rotor_blade_update(t):
    """a blade's update in one of the cases: the rotor dying or not, the blade's state, the rotor's go and fade, the
    blade's variant"""
    n = _next()
    dying, state, go, fade, variant = UPDATE_CASES[n - 1]
    rotor = _rotor(t, go=go, fade=fade, dying=dying, base=t.rng.getrandbits(16), size=1.5)
    c = _Calls(t)
    c.replace(MAKE_PIECE, 'pff>i', ret=0x1000 + n, tag=1)
    t.ret = None
    return [_blade(t, rotor, state=state, variant=variant, offset=t.rng.randint(-0x4000, 0x4000))]


def rotor_blade_draw(t):
    """a blade's draw, shallow: in its rotor's matrix turned by its angle, its model at (0, -4, 0) scaled"""
    rotor = _rotor(t, go=0, fade=0, dying=0, base=0, size=t.rng.uniform(0.5, 2.0))
    t.shallow = True
    t.ret = None
    return [_blade(t, rotor, state=0, variant=0, offset=t.rng.getrandbits(16))]

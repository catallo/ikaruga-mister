"""tests for match/src/sway_mine.c (tools/difftest.py; match/GUIDE.md says how they are written). A swaying mine is a family B
part's work (0x78 bytes) with its extra (0x14 bytes) at +0x78. part_b_make, area_probe, kill_burst and snd_shot_play are
recorders (they note their arguments and answer what the test chooses); the step and the maker run for real, so every
state, the burst and the culled end, and the sway's cosine (njCos, the game's) are compared."""
import struct

from model import _Calls

PART_B_MAKE = 0x8C09419C
AREA_PROBE = 0x8C08B1E4
KILL_BURST = 0x8C090394
SND_SHOT_PLAY = 0x8C07E1B0
SIGS = {'part_b_make': 'pi>p', 'area_probe': 'p>i', 'kill_burst': 'fippi', 'snd_shot_play': 'pi'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _extra(t, timer, base, amp, rate, angle):
    """a mine's extra (0x14 bytes): its timer, base x, amp, rate and angle; returns its address"""
    b = bytearray(0x14)
    struct.pack_into('<h', b, 0, timer)
    struct.pack_into('<3f', b, 4, base, amp, rate)
    struct.pack_into('<i', b, 0x10, angle)
    return t.bytes(bytes(b))


def sway_mine_step(t):
    t.ret = 'r0'
    k = _next()
    state = (0, 0, 1, 1, 2, 2, 2, 3)[k % 8]
    probe = (0, 1, 0)[k % 3]
    culled = (0, 1)[(k // 3) % 2]
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    b[0] = culled
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 0.0)
    struct.pack_into('<3f', b, 0x10, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), 0.0)
    b[0x68] = state
    struct.pack_into('<I', b, 0x78, _extra(t, (1, 2)[k % 2], t.rng.uniform(-30, 30), t.rng.uniform(-10, 10),
                                          t.rng.uniform(-0.2, 0.2), (0x100, 0x7E00, 0x7F00, 0x7FFF)[(k // 8) % 4]))
    c = _Calls(t)
    c.replace(AREA_PROBE, 'p>i', ret=probe)
    c.replace(KILL_BURST, 'fippi', tag=1, mem=[(1, 3, 0, 4), (2, 3, 0, 4)])
    c.replace(SND_SHOT_PLAY, 'pi', tag=2)
    return [t.bytes(bytes(b))]


def sway_mine_make(t):
    t.ret = 'r0'
    k = _next()
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<2f', spec, 0x18, t.rng.uniform(-10, 10), t.rng.uniform(-2, 2))
    spec[0x39] = (0, 1, 7, 255)[k % 4]
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x7C)))
    t.poke32(work + 0x78, _extra(t, 0, 0.0, 0.0, 0.0, 0))
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi>p', ret=0 if k % 5 == 4 else work, mem=[(0, 16, 0, 4)])
    return [t.bytes(bytes(spec))]

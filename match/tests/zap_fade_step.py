"""tests for match/src/zap_fade_step.c (tools/difftest.py; match/GUIDE.md says how they are written). The fade's work is a
family B part (0x7C bytes, junk) with its counter (a halfword) at its extra; the frame's time is poked. Nothing is called."""
import struct

FRAME_TIME = 0x8C200DF4          # DAT_8c200df4: the frame's time


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


_CALLS = [0]


def zap_fade_step(t):
    t.ret = 'r0'
    k = _next()
    t.pokef(FRAME_TIME, t.rng.uniform(0.01, 0.05))
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    w[0] = 1 if k % 3 == 0 else 0                              # culled
    struct.pack_into('<3f', w, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 0.0)
    struct.pack_into('<3f', w, 0x10, 0.0, t.rng.uniform(-0.05, 0.05), 0.0)
    w[0x68] = k % 4                                            # phase: 0, 1, 2, and 3 (none of them)
    extra = bytearray(t.rng.getrandbits(8) for _ in range(2))
    struct.pack_into('<H', extra, 0, (80, 81, 0, 76, 75, 200)[(k // 4) % 6])
    struct.pack_into('<I', w, 0x78, t.bytes(bytes(extra)))
    return [t.bytes(bytes(w))]

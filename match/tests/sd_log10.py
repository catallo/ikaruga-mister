"""tests for match/src/sd_log10.c (tools/difftest.py; match/GUIDE.md says how they are written).

The C library's log10 (in_log10s) runs as the game's code in both runs: it is pure maths. The argument is a float
(fr4) and the result comes back in fr0. c_errno (8C14B5A0) is set when the result is an infinity or a NaN, so the
inputs take in turn the ordinary values, zero, the negatives (NaN), an infinity and a NaN argument."""

import struct

C_ERRNO = 0x8C14B5A0
INF, NAN = float('inf'), float('nan')
# a signalling NaN: in_log10s gives back its quiet form (0x7FC00001), so a NaN result's mantissa always has bit 22 set
SNAN1 = struct.unpack('<f', struct.pack('<I', 0x7F800001))[0]


def sd_log10_checked(t):
    r = t.rng
    t.poke32(C_ERRNO, r.randrange(1 << 32))         # junk: a case that sets nothing must leave it as it is
    a = t.f(0.001, 1.0e6)
    k = r.randrange(7)
    if k == 0:
        a.x = 0.0                                   # log10 0: -infinity, 0x44C
    elif k == 1:
        a.x = -r.uniform(0.5, 100.0)                # a negative: NaN, 0x44D
    elif k == 2:
        a.x = INF                                   # +infinity: +infinity, 0x44C
    elif k == 3:
        a.x = NAN                                   # NaN: NaN, 0x44D
    elif k == 4:
        a.x = SNAN1                                 # a NaN: NaN, 0x44D
    t.ret = 'fr0'
    return [a]

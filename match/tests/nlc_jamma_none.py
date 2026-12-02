"""tests for match/src/nlc_jamma_none.c (tools/difftest.py; match/GUIDE.md says how they are written).

The I/O board's ID string (DAT_8c13c9dc, 128 bytes, written by the board's read) is the test's: a string of random
length, sometimes with no NUL inside the 128 bytes (the copy stops at the limit). The output bytes start as the
test likes; node 0 (nlaJAMMAInfo, 0xAC bytes a node) is given junk, so a field the routine leaves alone shows."""
import struct

from common import ARENA

ID_STRING = 0x8C13C9DC
OUT_BYTES = 0x8C13BAE8                  # DAT_8c13bae8 .. baeb: 4 bytes, the last the DIRC
INFO = 0x8C13CA94                       # nlaJAMMAInfo[0]
INFO_SIZE = 0xAC


def nlaJAMMANoNodeInfo(t):
    r = t.rng
    t.ret = None
    # the ID string: a name of up to 127 characters (the NUL inside 128 bytes) or 128 characters with none
    n = r.choice((0, 1, 5, 20, 127, 128))
    text = bytes(r.randrange(33, 127) for _ in range(n)) + (b'\0' if n < 128 else b'')
    for i, b in enumerate(text):
        t.poke8(ID_STRING + i, b)
    for i in range(len(text), 128):
        t.poke8(ID_STRING + i, r.randrange(1, 256))      # junk after the name: must not be copied past its NUL
    for i in range(4):
        t.poke8(OUT_BYTES + i, r.randrange(256))
    for i in range(INFO_SIZE):                           # node 0 full of junk, so each field the routine leaves shows
        t.poke8(INFO + i, r.randrange(256))
    return []

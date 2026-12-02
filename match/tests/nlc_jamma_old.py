"""tests for match/src/nlc_jamma_old.c (tools/difftest.py; match/GUIDE.md says how they are written).

The old JAMMA read's only callee, the reply (FUN_8c072d5c: the Maple bus), is a recorder: it touches the hardware and
returns nothing the routine uses. Everything else runs deep on the main board's 16 port bytes, which the test sets
(all the bit patterns of the inverted inputs, with the coins and the service)."""
from model import _Calls

PORTS = 0x8C13BAD8                  # nlaInput6149, 16 bytes
SIGS = {'FUN_8c072d5c': ''}
UNREACHED = {}


def nlaJAMMAOldRead(t):
    r = t.rng
    for i in range(16):
        t.poke8(PORTS + i, r.randrange(256))
    _Calls(t).replace(0x8C072D5C, '', 0)
    creditio = t.words([r.getrandbits(32)])
    coinin = t.words([r.getrandbits(32)])
    t.ret = None
    return [r.randrange(31), creditio, coinin]

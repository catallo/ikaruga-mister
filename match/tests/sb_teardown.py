"""tests for match/src/sb_teardown.c (tools/difftest.py; match/GUIDE.md says how they are written).

The destructor chain (DAT_8c14b5a4, the head) is built in the test's memory: its links, each node's routine (a
recorder, model.py's _Calls, which logs the routine's arguments in memory) and its argument. The static initialisers'
table (8C117208) has no routines: its start and end are the same address, as in the program."""
from model import _Calls

DTOR_HEAD = 0x8C14B5A4
TABLE = 0x8C117208

# the static initialisers' loop never runs: its start and end are the one address 8C117208 (the program has none)
UNREACHED = {'sb_static_initializers': 'the table has no routines: the start and the end are the same address (8C117208), so the call in the loop never runs'}


def sb_destroy_global_chain(t):
    c = _Calls(t)
    n = t.u32(0, 4)                                     # the chain's length: none to four destructors
    nodes = [t.buf(12) for _ in range(n)]
    for i, node in enumerate(nodes):
        routine = c.recorder('ii', 0, tag=i + 1)         # logs its argument and the -1
        t.poke32(node, nodes[i + 1] if i + 1 < n else 0)
        t.poke32(node + 4, routine)
        t.poke32(node + 8, t.rng.randrange(1 << 32))
    t.poke32(DTOR_HEAD, nodes[0] if n else 0)
    t.ret = None
    return []


def sb_static_initializers(t):
    t.poke32(TABLE, 0)                                  # the table's first word is never read (no routines)
    return []

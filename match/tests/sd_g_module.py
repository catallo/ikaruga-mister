"""tests for match/src/sd_g_module.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdModuleRefInit takes no arguments and has no path of its own: the library's state (sd_state, 8C12E430) is a block of
junk in the test's memory, whose pointers the routine sets. Everything it calls (memset) runs as the game's code in both
runs. The 25 calls differ only in the junk: the state's fields it does not set are left as they are, and the tables it
clears and marks are compared as memory."""
from common import ARENA

STATE = 0x8C12E430
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {'sdModuleRefInit': 'a loop (8C0617F2-8C061806, after the stream records are marked) is guarded by a test of r5, which the routine sets to 0 at its start and never changes: the test is always true, so the loop never runs (no input can reach it)'}


def _state(t):
    """the library's state: 0xD00 bytes of junk, and sd_state points at it"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    return st


def sdModuleRefInit(t):
    _state(t)
    t.ret = 'r0'
    return []

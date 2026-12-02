"""tests for match/src/sd_e_module.c (tools/difftest.py; match/GUIDE.md says how they are written).

The module handle is a junk record whose +0x6C word is the test's choice (1 is open). The trap's state is set, with
its callback zero; both routines run as the game's code."""
import struct

from common import ARENA

M = 0xFFFFFFFF
STATE, RUNNING = 0x8C12E430, 0x8C12E42C
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state, its trap's callback zero; the running flag set. Returns the state's address."""
    st = t.buf(0xD00)
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)
    t.poke32(STATE, st)
    t.poke32(RUNNING, 1)
    return st


def _handle(t, k):
    """a module handle (0x80 bytes) whose +0x6C is open (1) or one of the other values; or null, or -1"""
    choice = k % 6
    if choice == 0:
        return 0
    if choice == 1:
        return M
    h = t.buf(0x80)
    t.poke32(h + 0x6C, (1, 0, 2, 1, 0xFFFFFFFF)[choice - 2] & M)
    return h


def sdModuleCheckPort(t):
    k = _k('sdModuleCheckPort')
    t.ret = 'r0'
    _state(t)
    return [_handle(t, k)]


def sdModuleClose(t):
    k = _k('sdModuleClose')
    t.ret = 'r0'
    _state(t)
    return [_handle(t, k)]


# ---------------------------------------------------------------- opening a module

POOLS = (0xE0, 8), (0x460, 64), (0x2060, 16)     # the state's pools: (offset, records), one per kind


def sdModuleOpen(t):
    k = _k('sdModuleOpen')
    t.ret = 'r0'
    kind = (0x4944494D, 0x544F4853, 0x4D545350, 0x12345678)[k % 4]
    base = t.buf(0x2800)
    chosen = {0x4944494D: 0, 0x544F4853: 1, 0x4D545350: 2}.get(kind)
    for j, (off, n) in enumerate(POOLS):
        # the kind's pool full (k % 3 == 0), or with the first few open; the other pools all free (so a pool that
        # ran on into the next one would find a record)
        used = (n if k % 3 == 0 else t.u32(0, n)) if j == chosen else 0
        for i in range(n):
            t.poke32(base + off + 0x70 * i + 0x6C, 1 if i < used else 0)
    st = _state(t)
    struct.pack_into('<I', t.mem, st - ARENA, base)      # the state's first word: the table's base
    return [t.buf(4), kind]

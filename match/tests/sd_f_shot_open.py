"""tests for match/src/sd_f_shot_open.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdShotOpen takes a port handle: the library's state (sd_state, 8C12E430) is junk with its slot count (+0x35) and the
number of ports open (+0x38) set. sdModuleOpen (8C0615C8, the module's port open) and sdSysErrTrap (8C064510) are
recorders (model.py's _Calls) that log their arguments and return what the test chooses; everything else runs as the
game's code in both runs. The path is chosen by the call's number (_k): no state, a null handle, every slot open, the
open done, the open refused."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
MODULE_OPEN = 0x8C0615C8
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t, slots, opened):
    """the library's state: 0xD00 bytes of junk, with the slot count (+0x35) and the ports open (+0x38) set"""
    st = t.buf(0xD00)
    t.mem[st - ARENA + 0x35] = slots & 0xFF
    t.mem[st - ARENA + 0x38] = opened & 0xFF
    t.poke32(STATE, st)
    return st


def sdShotOpen(t):
    k = _k('sdShotOpen')
    t.ret = 'r0'
    trap = _Calls(t)
    trap.replace(SYS_ERR, 'ii', 0, 1)
    c = _Calls(t)
    handle = t.buf(0x40)
    case = k % 5
    if case == 0:
        t.poke32(STATE, 0)
        return [handle]
    if case == 1:
        _state(t, 8, 3)
        return [0]
    if case == 2:
        slots = t.rng.choice((1, 8, 0x10))
        _state(t, slots, slots)
        c.replace(MODULE_OPEN, 'pi>i', 0, 2)
        return [handle]
    _state(t, 8, t.rng.choice((0, 3, 7)))
    if case == 3:
        c.replace(MODULE_OPEN, 'pi>i', 0, 2)
    else:
        c.replace(MODULE_OPEN, 'pi>i', (0x0A000001, 0x05000001, 0x0F000001)[k % 3], 2)
    return [handle]

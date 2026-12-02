"""tests for match/src/sd_f_shot_play.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is junk with a pointer to it set; the port handle is a junk record. The bank's
map (sdSndMemBlockGetMap, 8C063EE4) and the host command queue (FUN_8c05eb6c, 8C05EB6C) are recorders (model.py's
_Calls): the map gives the bank's sound memory address and size that the test chooses, the queue returns what the
test chooses and its command is noted as the 8 bytes it points to. sdSysErrTrap (8C064510) is a recorder too.
Everything else runs as the game's code in both runs. The path is chosen by the call's number (_k): no state, a
null handle, a bad number or priority, the bank not mapped, the map refused, the play queued or refused."""
import struct

from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
CMD_QUEUE = 0x8C05EB6C
GET_MAP = 0x8C063EE4

COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk (only its address matters to the play)"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    return st


def sdShotPlay(t):
    k = _k('sdShotPlay')
    t.ret = 'r0'
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)
    handle = t.buf(0x40)
    # the numbers' edges (0, the top) come round in the calls, so each comparison is tested at its limit
    bank = (0, 127, t.rng.randint(0, 127))[k % 3]
    lst = (0, 127, t.rng.randint(0, 127))[k // 3 % 3]
    pri = (0, 31, t.rng.randint(0, 31))[k // 9 % 3]
    case = k % 7
    if case == 0:
        t.poke32(STATE, 0)
        return [handle, bank & M, lst & M, pri & M]
    if case == 1:
        _state(t)
        return [0, bank & M, lst & M, pri & M]
    if case == 2:
        _state(t)
        bad = ((-1, lst, pri), (bank, -1, pri), (bank, lst, -3), (bank, lst, 32))[k // 7 % 4]
        return [handle] + [v & M for v in bad]
    _state(t)
    ptr = t.u32(0x1000, 0x7FFF00)
    sz = t.u32(0x10, 0x4000)
    if case == 3:
        m = _Calls(t)
        m.replace(GET_MAP, 'ii--', 0, 2, put=((2, [0]), (3, [sz])))
        return [handle, bank & M, lst & M, pri & M]
    if case == 4:
        m = _Calls(t)
        m.replace(GET_MAP, 'ii--', (0x09000003, 0x09000103)[k // 7 % 2], 3)
        return [handle, bank & M, lst & M, pri & M]
    m = _Calls(t)
    m.replace(GET_MAP, 'ii--', 0, 4, put=((2, [ptr]), (3, [sz])))
    q = _Calls(t)
    q.replace(CMD_QUEUE, 'b8>i', 0 if case == 5 else 0x0A000001, 5)
    return [handle, bank & M, lst & M, pri & M]

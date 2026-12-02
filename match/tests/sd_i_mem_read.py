"""tests for match/src/sd_i_mem_read.c (tools/difftest.py; match/GUIDE.md says how they are written).

The sound memory's reads go through Sega's G2 copy FUN_8c02b094 (the AICA to memory). It is a recorder (_Calls): it
logs its source address and the step arguments, and writes the test's word into the destination it is given, as the
copy would. Nothing else is faked: the word and byte readers and the second copy run as the game's code."""
from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
COPY_IN = 0x8C02B094                # FUN_8c02b094(src, dst, size, count, src_mode, dst_mode): the AICA to memory

COUNTS = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _copy(t, value):
    """the copy from the AICA: the source address noted, the destination given the word value (the copy's result)"""
    c = _Calls(t)
    c.replace(COPY_IN, 'p-iiii', 0, 1, put=((1, [value]),))
    return c


def _word_addr(t, k):
    """a word address: aligned below 0x800000 (read), misaligned (the error), exactly 0x800000 and up (not read),
    negative as a signed value (read, the copy's address wrapping), the top word below 0x800000, and aligned ones
    above it"""
    r = k % 6
    if r == 0:
        return t.u32(0, 0x7FFFFF) & ~3
    if r == 1:
        return (t.u32(0, 0x7FFFFF) & ~3) | t.u32(1, 3)
    if r == 2:
        return 0x800000
    if r == 3:
        return t.u32(0x80000000, M) & ~3
    if r == 4:
        return 0x7FFFFC
    return t.u32(0x800000, 0x7FFFFFFF) & ~3


def _any_addr(t, k):
    """a byte or halfword address: below 0x800000 (read), exactly 0x7FFFFF and 0x800000 (the boundary), 0x800000 and
    up (not read), negative (read)"""
    r = k % 6
    if r == 0:
        return t.u32(0, 0x7FFFFF)
    if r == 1:
        return 0x7FFFFF
    if r == 2:
        return 0x800000
    if r == 3:
        return t.u32(0x800000, 0x7FFFFFFF)
    if r == 4:
        return t.u32(0x80000000, M)
    return t.u32(0x7FFF00, 0x7FFFFF)


def sdSndMemRead32(t):
    k = _k('sdSndMemRead32')
    t.ret = 'r0'
    _copy(t, t.u32(0, M))
    return [_word_addr(t, k), t.buf(4)]


def sdSndMemRead32Copy(t):
    k = _k('sdSndMemRead32Copy')
    t.ret = 'r0'
    _copy(t, t.u32(0, M))
    return [_word_addr(t, k), t.buf(4)]


def sdSndMemRead8(t):
    k = _k('sdSndMemRead8')
    t.ret = 'r0'
    _copy(t, t.u32(0, M))
    return [_any_addr(t, k), t.buf(1)]


def sdSndMemRead8Copy(t):
    k = _k('sdSndMemRead8Copy')
    t.ret = 'r0'
    _copy(t, t.u32(0, M))
    return [_any_addr(t, k), t.buf(1)]


def sdSndMemRead16(t):
    k = _k('sdSndMemRead16')
    t.ret = 'r0'
    _copy(t, t.u32(0, M))
    return [_any_addr(t, k), t.buf(2)]

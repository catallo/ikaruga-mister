"""tests for match/src/sd_i_mem_write.c (tools/difftest.py; match/GUIDE.md says how they are written).

The sound memory's writes go through Sega's G2 copy FUN_8c02b450 (memory to the AICA), a recorder (_Calls): it logs the
word it is given (the source's four bytes) and the destination address, and writes nothing. The byte writer reads the
word first through FUN_8c02b094, also a recorder, which gives the test's word (the copy's result). The word read and
the word write run as the game's code."""
from model import _Calls

M = 0xFFFFFFFF
COPY_IN = 0x8C02B094                # FUN_8c02b094(src, dst, size, count, src_mode, dst_mode): the AICA to memory
COPY_OUT = 0x8C02B450               # FUN_8c02b450: memory to the AICA, the same arguments

COUNTS = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _copies(t, read_value):
    """the copy from the AICA (the word read_value into the destination) and the copy to it (its source noted)"""
    c = _Calls(t)
    c.replace(COPY_IN, 'p-iiii', 0, 1, put=((1, [read_value]),))
    c.replace(COPY_OUT, 'b4piiii', 0, 2)
    return c


def _word_addr(t, k):
    """a word address: aligned below 0x800000 (written), misaligned (the error), exactly 0x800000 (not written),
    negative as a signed value (written, the address wrapping), the top word below 0x800000, and aligned ones above"""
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


def _byte_addr(t, k):
    """a byte address: below 0x800000 (written; each of the four bytes of a word in turn), exactly 0x7FFFFF and
    0x800000 (the boundary), 0x800000 and up (not written), negative (written)"""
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


def sdSndMemWrite32(t):
    k = _k('sdSndMemWrite32')
    t.ret = 'r0'
    _copies(t, 0)
    return [_word_addr(t, k), t.u32(0, M)]


def sdSndMemWrite8(t):
    k = _k('sdSndMemWrite8')
    t.ret = 'r0'
    _copies(t, t.u32(0, M))
    return [_byte_addr(t, k), t.u32(0, 255)]

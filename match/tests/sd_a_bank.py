"""tests for match/src/sd_a_bank.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdBankIsHeader: the data's first word is one of the six bank headers, or not, and its byte 4 is 2 or not; the state
and the data are missing on the first two calls. sdBankDownloadCalculateCheckSum: the bytes are summed into the
library's state until the count reaches the size minus 12; there the four bytes after are the check word, which is
the sum (or not). Each call's case is chosen by its number (_k). memcpy is the game's own (deep run)."""
import struct

from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
HEADERS = (0x424F4653, 0x42504653, 0x42444D53, 0x42504D53, 0x42534D53, 0x42534F53)
COUNTS = {}

SIGS = {}
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _trap(t):
    """sdSysErrTrap replaced by a recorder: its error code noted (not the routine's own address)"""
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)


def _state(t):
    """the library's state, large enough for the download fields (+0x444 to +0x458)"""
    st = t.buf(0x600)
    t.poke32(STATE, st)
    return st


def sdBankIsHeader(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdBankIsHeader')
    flag = t.buf(4)
    if k == 0:
        t.poke32(STATE, 0)
        data = t.buf(0x10)
    elif k == 1:
        _state(t)
        data = 0
    else:
        _state(t)
        w = HEADERS[k % 8] if k % 8 < 6 else t.u32(0, M)
        b = bytearray(t.rng.randbytes(16))
        b[0:4] = struct.pack('<I', w)
        b[4] = 2 if k % 3 else 3
        data = t.bytes(bytes(b))
    return [data, flag]


def sdBankDownloadCalculateCheckSum(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdBankDownloadCalculateCheckSum')
    st = _state(t)
    s0 = t.u32(0, M)
    t.poke32(st + 0x454, s0)
    t.poke32(st + 0x458, 0)
    mode = k % 5
    if mode == 0:                           # no bytes (zero or less): the loop is not run
        n = -t.u32(0, 3)
        t.poke32(st + 0x444, t.u32(0, 0x1000))
        return [t.buf(4), n & M]
    n = t.u32(1, 20)
    if mode == 4:                           # no check word reached: the bytes all added
        t.poke32(st + 0x444, 0x1000)
        data = bytearray(t.rng.randbytes(n + 4))
        return [t.bytes(bytes(data)), n]
    j = t.u32(1, n)                         # the count reaches the size minus 12 after the j-th byte
    t.poke32(st + 0x444, 12 + j)
    data = bytearray(t.rng.randbytes(n + 4))
    total = (s0 + sum(data[:j])) & M
    word = total if mode != 2 else (total ^ (t.u32(1, 0xFFFF) << 8)) & M
    data[j:j + 4] = struct.pack('<I', word)
    return [t.bytes(bytes(data)), n]

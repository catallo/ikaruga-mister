"""tests for match/src/sd_a_init.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdDrvInit (8C05DF8C) starts the sound driver from the driver image in a memory block's user set. The whole run is
shallow: the ARM7 reset, the copies to and from the AICA, the library's block routines and the rest are noted with
their arguments (SIGS). The routines whose results the start reads are recorders (_Calls): sdMemBlkGetUserSetPtr
gives the image, sdMemBlkGetUserSetCallback its callback, sdDrvGetExecCounter the counter (never 'DPMD', at least 10:
both loops end on their first call) and FUN_8c064170 the driver's word ('EXEC'). sdSysErrTrap is a recorder too.
Each call's case is chosen by its number (_k): the null handle, each header check failing, the image size at its
bounds and outside them, and the successful start with the sizes varied."""
import struct

from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
MAGIC = 0x56524453
EXEC = 0x43455845
BUSY = 0x44504D44
COUNTS = {}

SIGS = {
    'sdArm7ResetKeep': '', 'sdArm7ResetRel': '', 'sdDrvGetInfo': '',
    'sdSndMemClear': 'ii', 'sdMemBlkTransfer': 'pi>i', 'sdMemBlkSetRealUseAll': 'ppiii>i',
    'sdMemBlkSetRealUseCallback': 'ppp>i', 'FUN_8c05f2fc': 'p',
}

UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _image(t, case):
    """the driver image (0x100 bytes): the header's magic, its two bytes and its size (the word at +8), and the
    three bytes at +64 whose top word is checked against 0x2500000 to 0x2FFFFFF (the low byte is not in it)"""
    img = bytearray(0x100)
    img[0:4] = struct.pack('<I', MAGIC)
    img[4] = 2
    img[16] = 2
    struct.pack_into('<I', img, 8, t.u32(0x20, 0x10000))
    if case == 'magic':
        img[0:4] = struct.pack('<I', t.rng.choice((0x56524454, 0x12345678, 0x52445356)))
    elif case == 'b16':
        img[16] = t.rng.choice((0, 1, 3, 0x82))
    elif case == 'b4':
        img[4] = t.rng.choice((0, 1, 3, 0x82))
    else:
        v = {'low': 0x024FFF00, 'high': 0x03000000, 'neg': 0x82000000 | t.u32(0, 0xFFFFFF),
             'floor': 0x02000000, 'min': 0x02500000, 'max': 0x02FFFF00}.get(case)
        if v is None:                       # a size inside the range, anywhere in it
            v = t.u32(0x02500000, 0x02FFFFFF)
        img[64], img[65], img[66] = (v >> 24) & 0xFF, (v >> 16) & 0xFF, (v >> 8) & 0xFF
    return bytes(img)


CASES = ('handle', 'magic', 'b16', 'b4', 'low', 'high', 'neg', 'floor', 'min', 'max')


def sdDrvInit(t):
    t.ret = 'r0'
    t.shallow = True
    k = _k('sdDrvInit')
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)                  # sdSysErrTrap: the error noted (the routine's own address is not)
    st = t.buf(0x100)                               # sd_state, with its driver pointer at +0x8C
    t.poke32(STATE, st)
    drv = t.buf(0x200)
    t.poke32(st + 0x8C, drv)
    case = CASES[k] if k < len(CASES) else 'ok'
    if case == 'handle':
        handle, img = 0, None
    else:
        handle = t.buf(0x40)
        img = t.bytes(_image(t, case))
    # the exec counter: 10 or more, and never 'DPMD' (its loops end on the first call); 10 itself on some calls
    cnt = 10 if k % 2 else t.u32(11, M)
    if cnt == BUSY:
        cnt = BUSY + 1
    c.replace(0x8C05F530, 'p-', 0, 2, put=((1, [img or 0]),))                # sdMemBlkGetUserSetPtr: the image
    c.replace(0x8C05F4A8, 'p--', 0, 3, put=((1, [t.u32(0, M)]), (2, [t.u32(0, M)])))   # ...Callback
    c.replace(0x8C05DE1C, '-', 0, 4, put=((0, [cnt]),))                       # sdDrvGetExecCounter
    c.replace(0x8C064170, 'p-', 0, 5, put=((1, [EXEC]),))                     # FUN_8c064170
    return [handle]

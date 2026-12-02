"""tests for match/src/sd_d_midi.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is built in the test's memory: its port blocks at +0 (the port i block at
+0xE0 + 0x70 i), its slot table at +0x94 and the bytes at +0xAC to +0xAE. The routines of other ranges that the MIDI
routines call (the sequence routines, the module open and close, the host command queue, the slot readers) are
recorders (model.py's _Calls), which log their arguments and return what the test chooses; sdSysErrTrap is a recorder
too. The routines of this file run as the game's code, nested ones included (sdMidiResetPrm, sdMidiPrmDefault)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
QUEUE = 0x8C05EB6C
SEQ_STOP, MODULE_OPEN, MODULE_CLOSE = 0x8C060C34, 0x8C0615C8, 0x8C06158C
SEQ_SPEED, SEQ_CURADR, SEQ_TOTAL = 0x8C060904, 0x8C060884, 0x8C06098C
SLOT_BYTE, SLOT_HALF_PITCH, SLOT_HALF_ERR, SLOT_FLAGS = 0x8C0640EC, 0x8C06409C, 0x8C064128, 0x8C0641C0
# a slot reader's arguments: the slot (noted) and its buffer, in the routine's own stack ('-': not noted)
SLOT_SIG = 'p-'
CMD_RESET, CMD_CONT, PRM_DEF = 0x8C12E458, 0x8C12E46C, 0x8C0DA7C8
BUSY, NO_ENOUGH = 0x0B000003, 0x0A000001

SIGS = {
    'FUN_8c05eb6c': 'p>i', 'FUN_8c0640ec': 'pp', 'FUN_8c06409c': 'pp', 'FUN_8c064128': 'pp', 'FUN_8c0641c0': 'pp',
    'sdMidiSeqStop': 'p>i', 'sdModuleClose': 'p>i', 'sdModuleOpen': 'pi>i',
    'sdMidiSeqGetSpeed': 'pp>i', 'sdMidiSeqGetCurAdr': 'pp>i', 'sdMidiSeqGetTotalBeatTime': 'pp>i',
}

COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _pack(t, addr, off, fmt, *v):
    struct.pack_into(fmt, t.mem, addr - ARENA + off, *v)


def _trap(t, sig='-i'):
    """sdSysErrTrap as a recorder: the error noted; the routine's own address is not noted ('-'), since ours is laid
    elsewhere than the game's. sdMidiGetDrctLev traps under sdMidiGetStat's address, which is noted ('pi')."""
    c = _Calls(t)
    c.replace(SYS_ERR, sig, 0, 1)
    return c


def _state(t, k=None, ports=None, ac=0, ad=0, ae=0):
    """the library's state, with a port table, a slot table and the bytes at +0xAC to +0xAE; or none, by k"""
    if k is not None and k % 11 == 10:
        t.poke32(STATE, 0)
        return 0
    st = t.buf(0x100)
    base = t.buf(0x500) if ports is None else ports
    slots = t.buf(0x40 * 8)
    _pack(t, st, 0, '<I', base)
    _pack(t, st, 0x94, '<I', slots)
    _pack(t, st, 0xAC, '<BBB', ac, ad, ae)
    t.poke32(STATE, st)
    return st


def _handle(t, slot, flags=(0, 0, 0, 0), open_=1):
    """a MIDI port's block (0x70 bytes): the slot number, the four flag words (+0x44, +0x48, +0x5C, +0x60) and the
    open flag (+0x6C)"""
    h = t.buf(0x70)
    _pack(t, h, 0, '<b', slot)
    _pack(t, h, 0x44, '<I', flags[0])
    _pack(t, h, 0x48, '<I', flags[1])
    _pack(t, h, 0x5C, '<I', flags[2])
    _pack(t, h, 0x60, '<I', flags[3])
    _pack(t, h, 0x6C, '<I', open_)
    return h


def _slot_reader(t, addr, sig, words):
    """a slot reader as a recorder: it writes the given words at its buffer (argument 1)"""
    c = _Calls(t)
    c.replace(addr, sig, 0, 2, put=((1, words),))
    return c


def _seq_recorder(t, addr, ret, sig='pp>i'):
    """a sequence routine's getter: writes a word at its output"""
    c = _Calls(t)
    c.replace(addr, sig, ret, 3, put=((1, [t.rng.getrandbits(32)]),))
    return c


def _mods(t, k):
    """the recorders of the sequence routines, the module and the host queue, with the errors chosen by k"""
    queue = BUSY if k % 6 == 2 else 0
    _Calls(t).replace(QUEUE, SIGS['FUN_8c05eb6c'], queue, 4, mem=((0, 2, 0, 4),))
    _Calls(t).replace(SEQ_STOP, SIGS['sdMidiSeqStop'], BUSY if k % 5 == 1 else 0, 5)
    _Calls(t).replace(MODULE_CLOSE, SIGS['sdModuleClose'], NO_ENOUGH if k % 4 == 3 else 0, 6)


# ---------------------------------------------------------------- the close routines

def sdMidiClose(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiClose')
    _state(t, k)
    h = _handle(t, k % 8) if k % 7 != 3 else 0
    _mods(t, k)
    return [h]


def sdMidiCloseAll(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiCloseAll')
    ports = t.buf(0x500)
    for i in range(8):
        off = 0xE0 + 0x70 * i
        _pack(t, ports, off, '<b', i)
        _pack(t, ports, off + 0x6C, '<I', 1 if (k >> (i % 5)) & 1 or i == k % 8 else 0)
    _state(t, k, ports=ports)
    _mods(t, k)
    return []


# ---------------------------------------------------------------- the byte readers (slot + offset, less 0x80)

def _byte_get(t, name, off, trap_sig='-i'):
    t.ret = 'r0'
    _trap(t, trap_sig)
    k = _k(name)
    _state(t, k)
    h = _handle(t, k % 8) if k % 6 != 4 else 0
    out = t.buf(4) if k % 5 != 3 else 0
    _slot_reader(t, SLOT_BYTE, SLOT_SIG, [t.rng.getrandbits(32)])
    return [h, out]


def sdMidiGetDrctLev(t):
    # the trap is sdMidiGetStat's address (not this routine's), so it is noted
    return _byte_get(t, 'sdMidiGetDrctLev', 0xB, 'pi')


def sdMidiGetFxInLev(t):
    return _byte_get(t, 'sdMidiGetFxInLev', 9)


def sdMidiGetPan(t):
    return _byte_get(t, 'sdMidiGetPan', 6)


def sdMidiGetVol(t):
    return _byte_get(t, 'sdMidiGetVol', 4)


def sdMidiGetPitch(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiGetPitch')
    _state(t, k)
    h = _handle(t, k % 8) if k % 6 != 4 else 0
    out = t.buf(4) if k % 5 != 3 else 0
    _slot_reader(t, SLOT_HALF_PITCH, SLOT_SIG, [t.rng.getrandbits(32)])
    return [h, out]


# ---------------------------------------------------------------- the error word and the flags

def sdMidiGetErr(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiGetErr')
    ac = 2 if k % 4 else 1
    ad = 80 if k % 3 else 200
    ae = 1 if k % 2 else 2
    _state(t, k, ac=ac, ad=ad, ae=ae)
    h = _handle(t, k % 8)
    if k % 9 == 4:
        h = 0
    elif k % 9 == 7:
        h = M
    err = t.buf(4)
    if k % 7 == 6:
        err = 0
    elif k % 10 == 9:
        err = M
    _slot_reader(t, SLOT_HALF_ERR, SLOT_SIG, [t.rng.getrandbits(32)])
    return [h, err]


def sdMidiGetFlg(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiGetFlg')
    _state(t, k)
    flags = tuple(0 if (k >> j) & 1 else 1 for j in range(4))
    h = _handle(t, k % 8, flags=flags) if k % 6 != 4 else 0
    out = t.buf(4) if k % 5 != 3 else 0
    _slot_reader(t, SLOT_FLAGS, SLOT_SIG, [t.rng.getrandbits(32)])
    return [h, out]


# ---------------------------------------------------------------- the status block

def sdMidiGetStat(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiGetStat')
    _state(t, k, ac=2 if k % 4 else 1, ad=80 if k % 3 else 200, ae=1 if k % 2 else 2)
    h = _handle(t, k % 8, flags=(1, 0, 1, 0)) if k % 6 != 4 else 0
    stat = t.buf(0x20) if k % 5 != 3 else 0
    _slot_reader(t, SLOT_BYTE, SLOT_SIG, [t.rng.getrandbits(32)])
    _slot_reader(t, SLOT_HALF_PITCH, SLOT_SIG, [t.rng.getrandbits(32)])
    _slot_reader(t, SLOT_HALF_ERR, SLOT_SIG, [t.rng.getrandbits(32)])
    _slot_reader(t, SLOT_FLAGS, SLOT_SIG, [t.rng.getrandbits(32)])
    for addr in (SEQ_SPEED, SEQ_CURADR, SEQ_TOTAL):
        _seq_recorder(t, addr, 0, SIGS['sdMidiSeqGetSpeed'])
    return [h, stat]


# ---------------------------------------------------------------- open, reset, continue

def sdMidiOpen(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiOpen')
    _state(t, k)
    h = t.buf(4) if k % 5 != 3 else 0
    _Calls(t).replace(MODULE_OPEN, SIGS['sdModuleOpen'], NO_ENOUGH if k % 4 == 1 else 0, 7)
    return [h]


def sdMidiResetPrm(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiResetPrm')
    _state(t, k)
    h = _handle(t, k % 8) if k % 7 != 3 else 0
    _mods(t, k)
    return [h]


def sdMidiPrmDefault(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiPrmDefault')
    _state(t, k)
    h = _handle(t, k % 8) if k % 7 != 3 else 0
    return [h]


def sdMidiSeqContinue(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMidiSeqContinue')
    _state(t, k)
    h = _handle(t, k % 8) if k % 7 != 3 else 0
    _Calls(t).replace(QUEUE, SIGS['FUN_8c05eb6c'], BUSY if k % 3 == 2 else 0, 4, mem=((0, 2, 0, 4),))
    return [h]

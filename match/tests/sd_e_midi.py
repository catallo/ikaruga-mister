"""tests for match/src/sd_e_midi.c (tools/difftest.py; match/GUIDE.md says how they are written).

The state (sd_state) has the port table at +0x94; a port's handle is a byte (its port number, 0 to 3 here). The sound
memory's word reads (FUN_8c06409c, FUN_8c064170) are recorders that log their offset and write the word the test
chooses to the place they are given: the reads of the sound memory are the sound driver's, not run here."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE, RUNNING = 0x8C12E430, 0x8C12E42C
WORD_READ, BEAT_READ = 0x8C06409C, 0x8C064170
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk; the port table (+0x94) is a table of records, the trap's callback
    (+0xC88) none, the running flag set. Returns the state's address."""
    st = t.buf(0xD00)
    struct.pack_into('<II', t.mem, st - ARENA + 0x94, t.buf(0x100) & M, 0)
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)      # the error trap's callback: none
    t.poke32(STATE, st)
    t.poke32(RUNNING, 1)
    return st


def _no_state(t):
    t.poke32(STATE, 0)
    t.poke32(RUNNING, 0)


def _handle(t, port):
    """a port's handle: a byte holding its number, the rest junk"""
    h = t.buf(4)
    t.poke8(h, port)
    return h


def _read(t, put_value, name):
    """the sound memory's word read replaced by a recorder that writes the word, tagged by the routine"""
    c = _Calls(t)
    c.replace(WORD_READ if name != 'beat' else BEAT_READ, 'i-', 0, 40 if name == 'cur' else 41 if name == 'speed' else 42,
              put=((1, [put_value & M]),))


# ---------------------------------------------------------------- the queries of a port's sequence

def sdMidiSeqGetCurAdr(t):
    k = _k('sdMidiSeqGetCurAdr')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    handle = 0 if k % 6 == 1 else _handle(t, (0, 1, 2, 3)[k % 4])
    out = 0 if k % 7 == 2 else t.buf(4)
    _read(t, t.u32(0, M), 'cur')
    return [handle, out]


def sdMidiSeqGetSpeed(t):
    k = _k('sdMidiSeqGetSpeed')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    handle = 0 if k % 6 == 1 else _handle(t, (0, 1, 2, 3)[k % 4])
    out = 0 if k % 7 == 2 else t.buf(4)
    _read(t, t.u32(0, M), 'speed')
    return [handle, out]


def sdMidiSeqGetTotalBeatTime(t):
    k = _k('sdMidiSeqGetTotalBeatTime')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    handle = 0 if k % 6 == 1 else _handle(t, (0, 1, 2, 3)[k % 4])
    _read(t, t.u32(0, M), 'beat')
    return [handle, t.buf(4)]


# ---------------------------------------------------------------- the controls: the host command queue

QUEUE = 0x8C05EB6C
MAP_GET = 0x8C063EE4


def sdMidiSeqPause(t):
    k = _k('sdMidiSeqPause')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    h = t.buf(0x80)
    t.poke8(h, (0, 1, 2, 3, -1)[k % 5] & 0xFF)
    t.poke32(h + 0x68, (1, 0, 2, 1)[k % 4])
    handle = 0 if k % 6 == 1 else h
    _Calls(t).replace(QUEUE, 'b6', (0, 0, 0x0A000001)[k % 3], 50)
    return [handle]


def sdMidiSeqStopAll(t):
    k = _k('sdMidiSeqStopAll')
    t.ret = 'r0'
    if k % 3 == 0:
        _no_state(t)
    else:
        _state(t)
    _Calls(t).replace(QUEUE, 'b4', (0, 0x0A000001)[k % 2], 51)
    return []


def sdMidiSeqStop(t):
    k = _k('sdMidiSeqStop')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    h = t.buf(0x80)
    t.poke8(h, (0, 1, 2, 3, 5)[k % 5])
    t.poke32(h + 0x68, (1, 0, 2, 1)[k % 4])
    handle = 0 if k % 6 == 1 else h
    _Calls(t).replace(QUEUE, 'b6', (0, 0x0A000001)[k % 2], 52)
    return [handle]


def sdMidiSetFxInLev(t):
    k = _k('sdMidiSetFxInLev')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    h = t.buf(0x80)
    t.poke8(h, (0, 1, 2, 3, 5)[k % 5])
    handle = 0 if k % 6 == 1 else h
    _Calls(t).replace(QUEUE, 'b6', (0, 0, 0x0A000001)[k % 3], 53)
    return [handle, t.u32(0, 255)]


def sdMidiSeqPlay(t):
    k = _k('sdMidiSeqPlay')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    h = t.buf(0x80)
    t.poke8(h, (0, 1, 3)[k % 3])
    handle = 0 if k % 6 == 1 else h
    bank = (5, -1, 127, 0, -128)[k % 5] & 0xFF
    lst = (7, -1, 40, 0)[k % 4] & 0xFF
    prio = (2, 0x1F, 0x20, -1, 0)[(k // 5) % 5] & 0xFF
    ptr = 0 if k % 7 == 2 else t.buf(0x40)
    _Calls(t).replace(MAP_GET, 'ic--', (0, 0x0A000001)[k % 9 == 4], 54,
                      put=((2, [ptr]), (3, [0 if k % 11 == 3 else 0x800])))
    _Calls(t).replace(QUEUE, 'b8', (0, 0, 0x0A000001)[k % 3], 55)
    return [handle, bank, lst, prio]

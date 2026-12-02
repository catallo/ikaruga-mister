"""tests for match/src/sd_g_pstm_mem.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is junk with its work area (+0), its port table (+4: sixteen stream records) and
the sound memory's base (+0x94, kept low enough for the reads to be in the sound memory) set, its error callback (+0xC88)
zero. A stream's handle is its work block, whose first byte is its number.

The sound memory's reads go through the G2 copy FUN_8c02b094 (its destination word is put by the recorder, the value the
test chooses). The memory block routines (sdMemBlkCheck, sdMemBlkGetUserSetSz, sdMemBlkGetStat, sdMemBlkGetUserSetPtr,
sdMemBlkSetRealUseAll), the stream's transfer (sdPstmTransferWaveData), its stop (sdPstmStop) and the host command queue
(FUN_8c05eb6c) are recorders (model.py's _Calls) that log their arguments and return what the test chooses. The
stream's own routines (sdPstmGetCurAdr, sdPstmIsTransferWaveData, sdPstmPlay, sdSndMemBlockGetMap) run as the game's code
in both runs."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
CMD_QUEUE, G2_READ = 0x8C05EB6C, 0x8C02B094
MB_CHECK, MB_SZ, MB_STAT, MB_PTR, MB_USE = 0x8C05ECE0, 0x8C05F5A8, 0x8C05F430, 0x8C05F530, 0x8C05FBB8
TRANSFER, STOP = 0x8C062C70, 0x8C062B10
GET_MAP = 0x8C063EE4
COUNTS = {}

# the errors the recorders return: a buffer full (the queue), a bad handle (the memory block check)
BUF_FULL, BAD = 0x0A000001, 0x0A000003

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t, base=None):
    """the state: junk; its work area (+0) and port table (+4: 0x2A00 bytes) pointers; the sound memory's base (+0x94):
    a multiple of 4 below 0x700000 (or base) so every read of it is in the sound memory; the error callback (+0xC88) zero.
    Returns the table's address."""
    work = t.buf(0x2760)
    tab = t.buf(0x2A00)
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    struct.pack_into('<I', t.mem, st - ARENA, work)
    struct.pack_into('<I', t.mem, st - ARENA + 4, tab)
    struct.pack_into('<I', t.mem, st - ARENA + 0x94, base if base is not None else (t.u32(0, 0x6FFFF) & ~3))
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)
    return tab


def _handle(t, idx):
    """a stream's handle: a work block whose first byte is its number"""
    h = t.buf(0x70)
    t.mem[h - ARENA] = idx & 0xFF
    return h


def _port(t, tab, idx, fields):
    """a stream's record: the given fields (offset, format, value) written into it, the rest junk"""
    o = tab - ARENA + idx * 0x2A0
    for off, fmt, v in fields:
        struct.pack_into(fmt, t.mem, o + off, *(v if isinstance(v, tuple) else (v,)))


def _sound_read(t, word):
    """the G2 copy the sound memory's reads go through: its destination (the second argument) gets the word"""
    return _Calls(t).replace(G2_READ, 'p-iiii', 0, 5, put=((1, [word]),))   # dst: a stack word of the caller


def _map(t, sz):
    """the sound memory bank's map (sdSndMemBlockGetMap, the other file's table reader) is a recorder: the bank type and
    number noted, its size word put to the stream's (a stack word of the caller, not noted: the bank's address)"""
    return _Calls(t).replace(GET_MAP, 'ic--', 0, 15, put=((3, [sz]),))


def _mem_block(t, stat, sz, ptr, check=0):
    """the memory block routines of a stream's slot: the check's result (0: the block is good), the user size and state and
    pointer noted"""
    c = _Calls(t)
    c.replace(MB_CHECK, 'p>i', check, 6)
    c.replace(MB_SZ, 'p->i', 0, 7, put=((1, [sz]),))
    c.replace(MB_STAT, 'p->i', 0, 8, put=((1, [stat]),))
    c.replace(MB_PTR, 'p->i', 0, 9, put=((1, [ptr]),))
    c.replace(MB_USE, 'ppiip', 0, 10)
    c.replace(TRANSFER, 'pip>i', 0, 11)
    c.replace(STOP, 'p>i', 0, 12)
    c.replace(CMD_QUEUE, 'b20', 0, 1)


# ---------------------------------------------------------------- sdPstmGetCurAdr

def sdPstmGetCurAdr(t):
    k = _k('sdPstmGetCurAdr')
    t.ret = 'r0'
    tab = _state(t)
    _sound_read(t, t.u32(0, M))
    _map(t, t.u32(0, 0x30000))
    if k % 8 == 0:
        t.poke32(STATE, 0)                              # no state
        return [_handle(t, 0), 0, t.buf(4)]
    if k % 8 == 1:
        return [0, 0, t.buf(4)]                         # a null handle
    if k % 8 == 2:
        return [_handle(t, 0), 0, 0]                    # a null out pointer
    idx = t.u32(0, 15)
    num = (1, 2, 3, 4, 0, 2, 3, 4)[k % 8]
    slot = (0, 1, 2, 3, -1, 4)[k % 6]                  # slots the stream has, and ones it has not
    _port(t, tab, idx, [(9, '<b', num), (0x21C, '<4B', (0, 1, 2, 0x7F)),
                        (0x218, '<4B', (0, 3, 15, 7)), (0x220, '<i', (0, 1, 2, 3)[k % 4])])
    return [_handle(t, idx), slot & M, t.buf(4)]


# ---------------------------------------------------------------- sdPstmIsTransferWaveData

def sdPstmIsTransferWaveData(t):
    k = _k('sdPstmIsTransferWaveData')
    t.ret = 'r0'
    tab = _state(t)
    _sound_read(t, t.u32(0, 0x3FFFF))
    # mode 0's limit (0xF000) is reached by the bank's size on every 4th call, and the length is the limit then
    _map(t, 0xF000 + t.u32(0, 0x1000) if k % 4 == 0 else t.u32(0, 0x30000))
    if k % 8 == 0:
        t.poke32(STATE, 0)                              # no state
        return [_handle(t, 0), 0, 4, t.buf(4)]
    if k % 8 == 1:
        return [0, 0, 4, t.buf(4)]                      # a null handle
    if k % 8 == 2:
        return [_handle(t, 0), 0, 4, 0]                 # a null out pointer
    idx = t.u32(0, 15)
    slot = t.u32(0, 3)
    flag = (0, 1, 2)[k % 3]                             # the slot started (1) or not
    pos = [t.u32(0, 0x3FFFF) for _ in range(4)]
    _port(t, tab, idx, [(9, '<b', 4), (0x218, '<4B', (t.u32(0, 15), t.u32(0, 15), t.u32(0, 15), t.u32(0, 15))),
                        (0x220, '<i', (0, 1, 2, 3)[k % 4]), (0x228, '<4i', (flag, flag, flag, flag)),
                        (0x238, '<4i', tuple(pos))])
    length = 0xF000 if k % 4 == 0 else t.u32(0, 0x20000)
    return [_handle(t, idx), slot, length, t.buf(4)]


# ---------------------------------------------------------------- sdPstmOnMemServer

def sdPstmOnMemServer(t):
    # the call's number as a mixed radix: the stream on memory (k % 3), the memory block's check (k // 3), the stream's
    # clear flag (k // 6), the data ahead of the position (k // 12), and the play request (k // 2), so every path is taken
    k = _k('sdPstmOnMemServer')
    t.ret = 'r0'
    tab = _state(t)
    _sound_read(t, t.u32(0, 0x3FFFF))
    _map(t, t.u32(0, 0x30000))
    ahead = (k // 12) % 2 == 1
    pos0 = t.u32(0, 0x3FFF) if ahead else t.u32(0x4000, 0x40000)
    sz = pos0 + t.u32(1, 0x3FFF) if ahead else t.u32(0, pos0)      # the data is ahead of the first slot, or not
    _mem_block(t, (0, 1, 2)[k % 3], sz & M, t.buf(4), check=(0, BAD)[(k // 3) % 2])
    if k % 9 == 0:
        t.poke32(STATE, 0)                              # no state
        return [_handle(t, 0)]
    if k % 9 == 1:
        return [0]                                      # a null handle
    idx = t.u32(0, 15)
    num = (1, 2, 3, 4, 0)[k % 5]
    handles = tuple(t.buf(0x40) for _ in range(4))
    pos = (pos0, t.u32(0, 0x40000), t.u32(0, 0x40000), t.u32(0, 0x40000))
    _port(t, tab, idx, [(8, '<b', 0), (9, '<b', num), (0x264, '<i', (1, 0, 1)[k % 3]),
                        (0x268, '<i', t.u32(0, 0x4000)), (0x26C, '<i', (k // 6) % 2),
                        (0x258, '<i', (0, 1, 2)[k % 3]), (0x25C, '<i', t.u32(0, 0xFFFF)),
                        (0x260, '<i', (k // 2) % 2), (0x280, '<4i', pos),
                        (0x290, '<4I', handles), (0x228, '<4i', (0, 1, 0, 1)), (0x220, '<i', (0, 1, 2)[k % 3]),
                        (0x20C, '<4h', (-1, t.u32(0, 0x7FFF), -1, 100))])
    return [_handle(t, idx)]

"""tests for match_test/src/tm_main.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).

Every routine here is shallow: the libraries it calls (the hardware, the heap, the file system, the sound driver) cannot
run in a test, so each call is noted with its arguments (SIGS). The routines of this file that it calls (tm_irq_mask,
tm_static_init, tm_static_fini) are noted too; each has its own test. sdMemBlkCreate is replaced by a recorder that gives
back a junk handle through its pointer (the library fills it in). The static initialisers' and destructors' tables are
empty in this program (the start and the end are one address), so their loops' bodies never run."""
from model import _Calls

SIGS = {
    'tm_irq_mask': 'i>i', 'tm_static_init': '', 'tm_static_fini': '',
    'syWaitVBlankBorder': 'i', 'syHwInit': 'p', 'syMallocInit': 'pi', 'syFbrInitEx': 'pipi',
    'pdInitPeripheral': 'ipp', 'syCallbackInit': '', 'FUN_8c0221b6': 'ipip', 'syFsInit': '',
    'syFsFinish': '', 'gdFsFinish': '', 'syCallbackFinish': '', 'pdExitPeripheral': '', 'syFbrExit': '',
    'syMallocFinish': '', 'syHwFinish': '',
    'sb_static_initializers': '', 'sb_destroy_global_chain': '',
    'syMalloc': 'i>p', 'syMemCopy4': 'ppi', 'FUN_8c041dd8': 'iii', 'sdMemBlkSetPrm': 'ppipp',
    'sdDrvInit': 'p', 'sdMemBlkDestroy': 'p', 'sdMemBlkSetTransferMode': 'i', 'syFree': 'p',
}

SD_MEMBLK_CREATE = 0x8C041F8C
HEAP_START = 0x8C04FAE0                 # DAT_8c04fae0: the first free address after the program

UNREACHED = {
    'tm_static_init': 'the static initialisers\' table is empty: its start and its end are the one address 8C052760, so the call in the loop never runs',
    'tm_static_fini': 'the destructors\' table is empty: its start and its end are the one address 8C052760, so the call in the loop never runs',
}


def tm_init(t):
    t.shallow = True
    t.poke32(HEAP_START, t.rng.getrandbits(32))     # the heap starts at a free address the program left (any)
    t.ret = None
    return []


def tm_irq_mask(t):
    t.ret = 'r0'
    return [t.u32(0, 0xFFFFFFFF)]                   # the low four bits set the mask; the rest of the word is ignored


def tm_exit(t):
    t.shallow = True
    t.ret = None
    return []


def tm_static_init(t):
    t.shallow = True
    t.ret = None
    return []


def tm_static_fini(t):
    t.shallow = True
    t.ret = None
    return []


def tm_snd_init(t):
    t.shallow = True
    c = _Calls(t)
    handle = t.buf(0x40)                            # the junk memory block the library's create hands back
    c.replace(SD_MEMBLK_CREATE, 'p', ret=0, tag=1, put=((0, [handle]),))
    t.ret = None
    return []

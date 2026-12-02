"""tests for match/src/sy_sys.c (tools/difftest.py; match/GUIDE.md says how they are written).

syFbrInitEx runs deep: its three callees are replaced by recorders (model.py's _Calls) that note their arguments and
return what the test chooses, so each of the three failure paths runs. The other routines call the hardware, the
file system, Kamui or the callback table's handler, and run shallow: each call is noted with its arguments and given
a made-up result. The callback table is poked: 256 entries with the in-use byte set on about half of them."""
from model import _Calls

SIGS = {
    'syFbrInit': 'pi>i', 'syFbrSetIntStack': 'p>i', 'syFbrConvertThreadToFiber': 'p>i',
    'kmyWaitVBlank': 'i', 'kmSetBorderColor': '----i',
    'FUN_8c073668': '', 'FUN_8c071252': '', 'FUN_8c02c504': 'i',
    'cvFsInit': '>i', 'cvFsAddDev': 'ppi>i', 'cvFsSetDefDev': 'p>i', 'cvFsFinish': '>i',
    'vmsfs_ismount': 'i>i',
}

FBR_INIT, FBR_SET_STACK, FBR_CONVERT = 0x8C0299C8, 0x8C029B82, 0x8C029AB6
SY_CB_TABLE = 0x8C119E14
HW_FF = 0xA05F811C

COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def syFbrInitEx(t):
    # the four cases in turn: syFbrInit fails; syFbrSetIntStack fails; both succeed (two of them, the result of
    # the last is the routine's own)
    k = _k('syFbrInitEx')
    c = _Calls(t)
    c.replace(FBR_INIT, 'pi', 0xFFFFFFFF if k % 4 == 0 else 0, tag=1)
    c.replace(FBR_SET_STACK, 'p', 0xFFFFFFFF if k % 4 == 1 else 0, tag=2)
    c.replace(FBR_CONVERT, 'p', t.u32(0, 0xFFFFFFFF), tag=3)
    return [t.buf(0x40), t.u32(1, 16), t.buf(0x20), t.u32(0, 0xFFFFFFFF)]


def syFbrExit(t):
    t.ret = 'r0'
    return []


def syWaitVBlankBorder(t):
    t.shallow = True
    return [t.u32(0, 0xFFFFFFFF)]


def sy_hw_ff_and_stop(t):
    t.shallow = True
    t.devices = {HW_FF: 0}          # the register written (a 32-bit store, noted with its value)
    return []


def syCallbackInit(t):
    return []


def syCallbackFinish(t):
    t.shallow = True
    for i in range(0x100):
        flag = t.rng.choice((0, 1, 1, 2))
        t.poke8(SY_CB_TABLE + 16 * i + 12, t.u32(0, 255))
        t.poke8(SY_CB_TABLE + 16 * i + 13, flag)
    t.poke8(SY_CB_TABLE + 16 * 0x100 + 13, 1)     # the entry after the last: a loop one too long would call it
    return []


def syFsInit(t):
    t.shallow = True
    return []


def syFsFinish(t):
    t.shallow = True
    return []


def buIsReady(t):
    t.shallow = True
    return [t.u32(0, 7)]

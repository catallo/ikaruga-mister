"""tests for match/src/sy_rtc.c (tools/difftest.py; match/GUIDE.md says how they are written).

The clock's unit and the chained handler are the library's own: they live in the program's bss, poked here. The
clock's reads (FUN_8c02a228 to FUN_8c02a3e0) touch the hardware, so the routines that call them run shallow: each call
is noted with its arguments and given a made-up result. syRtcDateToCount runs deep: it only reads the month table in
the image and copies on its own stack."""
import struct

from common import ARENA

RTC_DEV, RTC_STATUS, RTC_CHAIN = 0x8C119CA0, 0x8C119CA4, 0x8C119CA8

SIGS = {
    'FUN_8c02a228': '>i', 'FUN_8c02a050': 'ip', 'FUN_8c02a384': 'iii>i', 'FUN_8c02a3e0': 'p>i',
    'syRtcExecServer': '', 'syChainAddHandler': 'ipii>i', 'FUN_8c02c504': 'i',
}

COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def syRtcInit(t):
    t.shallow = True
    t.ret = 'r0'
    return []


def syRtcFinish(t):
    t.shallow = True
    t.poke32(RTC_DEV, t.u32(0, 3))
    t.poke32(RTC_CHAIN, t.u32(0, 0xFFFF))
    return []


def syRtcGetDate(t):
    # bit 0 of the status both ways over the 25 calls: the unit is opened again on the odd ones
    t.shallow = True
    t.ret = 'r0'
    t.poke32(RTC_STATUS, (_k('syRtcGetDate') & 1) | (t.u32(0, 0xFFFFFFFF) & ~1))
    t.poke32(RTC_DEV, t.u32(0, 3))
    return [t.buf(10)]


def syRtcDateToCount(t):
    """a date in the SYS_RTC_DATE layout: year (2 bytes), month, day, hour, minute, second, then two bytes the
    routine does not read. Each fourth call is a leap year in January to March (the one leap-day branch)."""
    k = _k('syRtcDateToCount')
    if k % 4 == 0:
        year = 4 * t.rng.randint(487, 521)      # 1948 to 2084
        month = t.rng.choice((1, 2, 3))      # March too: the leap-day test is month < 3
    else:
        year = t.u32(1950, 2085)
        month = t.u32(1, 12)
    date = struct.pack('<HBBBBB', year, month, t.u32(1, 31), t.u32(0, 23), t.u32(0, 59), t.u32(0, 59))
    return [t.bytes(date + bytes(3)), t.buf(4)]

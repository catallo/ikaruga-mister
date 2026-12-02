"""tests for match/src/nla_time.c (tools/difftest.py; match/GUIDE.md says how they are written).

The board's timer is two 16-bit registers (0xA0710000 and 0xA0710004, read as words: the test gives them their
values). The total time record (pointed at by 8C13BAFC) and the count at the start (8C13CA5C) are the test's."""

TIMER_HI, TIMER_LO = 0x00710000, 0x00710004     # the registers' physical addresses (difftest.run masks the keys)
RECORD_PTR = 0x8C13BAFC
ORIGIN = 0x8C13CA5C


def nlaUpdateTotalTime(t):
    r = t.rng
    t.devices = {TIMER_HI: r.randrange(1 << 32), TIMER_LO: r.randrange(1 << 32)}
    # the record and the origin: junk kept before, and a start count that is sometimes above the timer's
    rec = t.words([r.randrange(1 << 32), r.randrange(1 << 32)])
    t.poke32(RECORD_PTR, rec)
    t.poke32(ORIGIN, r.randrange(1 << 32))
    t.ret = None
    return []

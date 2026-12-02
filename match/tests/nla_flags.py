"""tests for match/src/nla_flags.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

FLAG = 0x8C13BD80                   # NLA_SYSTEM_FLAG: Country, SoundFlag, MonitorType, DisplayMode, GameID[4]
DIP = 0x8C13BD7C                    # nlaDIPSwitch
RELEASE = 0x8C13BD78                # the release boot ROM flag


def nlaGetSystemFlag(t):
    t.ret = 'r0'
    return []


def nla_sysflag_check(t):
    r = t.rng
    t.ret = 'r0'
    return [t.words([r.randrange(8), r.choice((0, 1, 1, 2, 3)), r.choice((0, 1, 1, 2, 4)), r.randrange(4)])]


def nla_sysflag_unpack(t):
    r = t.rng
    t.poke8(DIP, r.randrange(16))
    t.ret = 'r0'
    # the sound and the monitor in range half the time (else the check puts the display mode back to 31K)
    first = r.choice((0x00, 0x01, 0x10, 0x11)) if r.random() < 0.5 else r.randrange(256)
    return [t.bytes(bytes([first] + [r.randrange(256) for _ in range(4)])), t.buf(0x14), r.randrange(8)]


def nla_sysflag_pack(t):
    r = t.rng
    flag = t.words([r.randrange(8), r.choice((0, 1, 2, 9)), r.choice((0, 1, 3, 7)), r.randrange(4),
                    r.randrange(256), r.randrange(256), r.randrange(256), r.randrange(256)])
    return [flag, t.buf(5)]


def nlaSetSystemFlagForce(t):
    r = t.rng
    t.ret = 'r0'
    return [r.randrange(8), r.choice((0, 1, 1, 2, 5)), r.choice((0, 1, 2, 4)), r.choice((0, 1, 2, 3))]


def nlaCheckReleaseBootROM(t):
    t.poke32(RELEASE, t.rng.choice((0, 1, 1, 2)))
    t.ret = 'r0'
    return []

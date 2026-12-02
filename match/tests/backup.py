"""tests for match/src/backup.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from main import _fakes        # callees faked in the program itself: see match/tests/main.py

BACKUP = 0x8C1E4044             # Backup: +0x10 the settings, +0x1C the rankings, +0x3C1C the records
RECORDS = BACKUP + 0x3C1C       # games, time_total, time_longest, time_games, time_shortest, minutes[21]
ID = b'BACKUP.C Ver 1G\0'
COUNTS, ONCE, TIME, TIME_ONCE = 0x8C174DEC, 0x8C174DF4, 0x8C174DF8, 0x8C174DFC
SEL = 0x8C174E14


def _id(t):
    """the backup's id: the game's, or one differing somewhere (a byte, shorter, longer, junk)"""
    k = t.u32(0, 5)
    s = bytearray(ID + bytes(t.rng.randrange(256) for _ in range(4)))
    if k == 1:
        s[t.u32(0, 14)] ^= 1 << t.u32(0, 7)
    elif k == 2:
        s[t.u32(0, 14)] = 0
    elif k == 3:
        s[15] = t.u32(1, 255)
    elif k == 4:
        s = bytearray(t.rng.randrange(256) for _ in range(20))
    for i, b in enumerate(s):
        t.poke8(BACKUP + i, b)


# the entry tests of two loops compare the loops' starting constants (0 with 4, 0 with 20), which always pass: the
# exits behind them cannot run (the loops' ends are tested at their bottoms)
UNREACHED = {'backup_default_ranks': 'the first test of each loop compares its starting value 0 with its count (4, '
                                     '20): always passes, so its exit cannot be taken'}


def backup_check(t):
    _id(t)
    t.ret = 'r0'
    return []


def _junk(t, addr, n):
    for a in range(addr, addr + n, 4):
        t.poke32(a, t.rng.getrandbits(32))


def backup_default_settings(t):
    _junk(t, BACKUP, 0x20)
    return []


def backup_default_ranks(t):
    for a in range(BACKUP + 0x1C, BACKUP + 0x1C + 0x3C00, 4 * t.u32(1, 9)):
        t.poke32(a, t.rng.getrandbits(32))
    return []


def backup_default_records(t):
    _junk(t, RECORDS, 0x6C)                 # and the word after minutes, which a loop one too long would write
    return []


def backup_apply(t):
    # deep (backup_check and backup_default run); the sound routines faked
    _fakes(t, {'snd_set_stereo': 0, 'snd_set_mono': 0}, [0] * 4)
    _id(t)
    for i in range(0x10, 0x1C):
        t.poke8(BACKUP + i, t.rng.choice((0, 1, 2, 3, 3, 4, 0xFF)))
    t.poke8(SEL, t.u32(0, 255))
    t.ret = 'r0'
    return []


def _u32(t):
    return t.rng.choice((0, 1, 59, 60, 61, 3599, 3600, 72000, 0xFFFFFFFF - 100, 0xFFFFFFFF, t.rng.getrandbits(32),
                         t.u32(0, 200000)))


def backup_add_time(t):
    t.poke8(TIME_ONCE, t.rng.choice((0, 1, 0x7F, 0x80, 0xFF)))
    v = _u32(t)
    t.poke32(TIME, v)
    s = v // 60
    # time_total at the limit that the addition keeps: exactly 0xFFFFFFFF - s, one more or one less
    t.poke32(RECORDS + 4, t.rng.choice((0xFFFFFFFF - s, 0xFFFFFFFF - s + 1, 0xFFFFFFFF - s - 1, _u32(t)) ) & 0xFFFFFFFF)
    return []


def backup_add_game(t):
    p = t.u32(0, 1)
    lens = []
    for i in range(2):
        t.poke8(ONCE + i, t.rng.choice((0, 1, 0x7F, 0x80, 0xFF)))
        n = t.rng.choice((0, 59, 60, 3600, 59 * 60 * 3, 60 * 60 * 20, 60 * 60 * 21,
                          t.rng.getrandbits(32), t.u32(0, 60 * 60 * 25)))
        t.poke32(COUNTS + 4 * i, n)
        lens.append(n)
    s = lens[p] // 60                       # the game's length in seconds, as the routine takes it
    for i in range(5):
        t.poke32(RECORDS + 4 * i, _u32(t))
    t.poke32(RECORDS + 0, t.rng.choice((0xFFFFFFFE, 0xFFFFFFFF, _u32(t))))              # games at its limit
    t.poke32(RECORDS + 12, t.rng.choice((0xFFFFFFFF, 0xFFFFFFFE, _u32(t))))            # time_games at its limit
    t.poke32(RECORDS + 8, t.rng.choice((s, s, s + 1, s - 1 if s else 0, _u32(t))) & 0xFFFFFFFF)   # longest
    t.poke32(RECORDS + 16, t.rng.choice((s, s + 1, 0xFFFFFFFF, _u32(t))) & 0xFFFFFFFF)            # shortest
    for i in range(21):
        t.poke32(RECORDS + 20 + 4 * i, t.rng.choice((0, 5, 0xFFFFFFFE, 0xFFFFFFFF)))
    return [p | t.rng.choice((0, 0x100, 0xFF00))]

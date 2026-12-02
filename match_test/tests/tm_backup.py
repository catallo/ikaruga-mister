"""tests for match_test/src/tm_backup.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).
The backup area at 8C0BA990 is global RAM: each test fills it with junk first (the same in both runs), so a byte the
game sets and ours leaves out shows. FUN_8c048afa (waits for a hardware flag) and strcmp (Sega's movie
player init) are shallow: their calls are noted, and the stubbed strcmp returns 0 to 3, so both of
probe's paths run."""

SIGS = {'FUN_8c048afa': '', 'strcmp': 'b16p>i'}

BACKUP = 0x8C0BA990
AREA = 0x3C84            # the bytes the routines touch: up to the book-keeping words' end


def _junk(t):
    for a in range(BACKUP, BACKUP + AREA, 4):
        t.poke32(a, t.rng.getrandbits(32))


def tm_backup_wait(t):
    t.shallow = True
    t.ret = 'r0'
    return []


def tm_backup_probe(t):
    t.shallow = True
    t.ret = 'r0'
    return []


def tm_backup_default_settings(t):
    _junk(t)
    t.ret = None
    return []


def tm_backup_init_table(t):
    _junk(t)
    t.ret = None
    return []


def tm_backup_clear_counts(t):
    _junk(t)
    t.ret = None
    return []


def tm_backup_init(t):
    _junk(t)
    t.ret = None
    return []

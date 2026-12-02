"""tests for match/src/boot.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls
from sprite2d import BANKS, COLOR_A, DRAW_CALLS, QUAD_MAKERS, _quad, _record, _screen, _words

SYS_RTC_GET, SYRTC_DATE_TO_COUNT = 0x8C029EC6, 0x8C029FBC
NJ_START_DRAW, NJ_RENDER = 0x8C05BE70, 0x8C05BFB0
BANK_LOAD_NOW, BANK_LOAD_NOW_CB = 0x8C07F640, 0x8C07F658
BACKUP_DEFAULT, BACKUP_APPLY = 0x8C07FB6C, 0x8C07FBAC
BACKUP_CHECK = 0x8C0731E8
BOOT_TITLE_DRAW = 0x8C0808B4

# mode01_boot's for (;;) when the Backup cannot be used (the switch's -1 case) never ends, so a run cannot come
# back from it: its instructions (8C080972 to 8C0809AE) are not run by any call
UNREACHED = {'mode01_boot': "the Backup-cannot-be-used case shows its message and loops for ever (for (;;)); "
                            "no run can end there, so its 31 instructions (8C080972 to 8C0809AE) are only read from the listing"}


def boot_wait_draw(t):
    """the seconds left (text_printf, drawn by the recorders) and the six sprites of bank 2 (sprite_draw_pos, run
    deep: bank 2's sets hold the sprites' quads; the quad makers sometimes draw nothing)"""
    r = t.rng
    _record(t, DRAW_CALLS)
    _screen(t)
    t.poke32(COLOR_A, r.getrandbits(32))
    quads0 = t.bytes(b''.join(_quad(t) for _ in range(5)))
    quads1 = t.bytes(_quad(t))
    sets = [0, t.words([r.getrandbits(32), quads0]), 1, t.words([r.getrandbits(32), quads1])]
    t.poke32(BANKS + 0x40 * 2 + 0x30, t.words(sets))
    if r.randrange(4) == 0:
        nothing = t.bytes(_words([0x000B, 0xE001]))         # rts; mov #1,r0
        for i in range(16):
            t.poke32(QUAD_MAKERS + 4 * i, nothing)
    frames = r.choice((0, 1, 59, 60, 61, 18000, r.randrange(18001)))
    work = t.bytes(bytes(0x18) + struct.pack('<BxxxI', r.randrange(2), frames))     # header, then the work
    return [work + 0x18]


def boot_wait_create(t):
    """the task (task_create, run deep with syMalloc replaced): the work's frames are 18000"""
    return []


def boot_title_draw(t):
    """the three lines, through text_printf (its drawing replaced by the recorders)"""
    _record(t, DRAW_CALLS)
    return []


def mode01_boot(t):
    """the boot, shallow in its own parts: the RTC, the draws, the bank loads and the Backup check are recorders
    that return what the test chooses (the check: 0, 1, 2 or 3; -1 is UNREACHED); backup_default, menu_reset and
    boot_wait_create run deep"""
    c = _Calls(t)
    c.replace(SYS_RTC_GET, 'p', 0, 1)
    c.replace(SYRTC_DATE_TO_COUNT, 'pp', 0, 2)
    c.replace(NJ_START_DRAW, '', 0, 3)
    c.replace(BOOT_TITLE_DRAW, '', 0, 4)
    c.replace(NJ_RENDER, '', 0, 5)
    c.replace(BANK_LOAD_NOW_CB, 'pipi', 0, 6)
    c.replace(BANK_LOAD_NOW, 'pip', 0, 7)
    c.replace(BACKUP_CHECK, 'ip', t.rng.choice((0, 1, 2, 3)), 8)
    c.replace(BACKUP_APPLY, '', 0, 9)
    t.ret = 'r0'
    return []

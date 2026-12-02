"""common.py: what the tests of several sources share (import it: from common import ...). SIGS here are the
signatures of Sega's library routines and of the game's shared ones, for shallow tests; a test file adds its own
in its own SIGS."""
import struct

TASK_LISTS = 0x8C174E58
ARENA = 0x8CD00000          # where a T puts what a test makes (t.mem[address - ARENA])

# one letter an argument (i: an integer, p: a pointer, f: a float), then > and what comes back (i, p, f) if anything
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'task_list_end': 'ii', 'task_list_free': 'ii',
    'task_list_end_update': 'ip', 'rand16': '>i', 'rand_f': '>f', 'atan2f': 'ff>f', 'njSqrt': 'f>f',
    'njSetPaletteMode': 'i', 'nuLoadPaletteFile': 'pp>i', 'njSetPaletteData': 'iip', 'njSetEORCallback': 'p',
    'njDrawPolygon2DExStart': 'i', 'njDrawPolygon2DExSetData': 'pi', 'njDrawPolygon2DExEnd': '',
    'njReLoadTextureLodNumG': 'ipi>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njRotateZ': 'pi',
    'njCalcPointEx': 'pp', 'njCalcScreen': 'ppp>i', 'njGetTranslation': 'pp', 'njClipZ': 'ff', 'njFogDisable': '',
}


def _tasks(t, n, with_end=False):
    """n tasks in a chain (level, dying, update, draw, end, prev, next); returns their addresses"""
    base = t.bytes(bytes(0x18 * n))
    addrs = [base + 0x18 * i for i in range(n)]
    for i, a in enumerate(addrs):
        o = a - ARENA
        t.mem[o] = t.rng.choice((0x20, 0x80, 0x80, 200, 0xFF))
        t.mem[o + 1] = t.rng.choice((0, 0, 0, 1, 2))
        struct.pack_into('<5I', t.mem, o + 4, t.rng.choice((0x8C080830, 0x8C087A38)), 0, 0,
                         addrs[i - 1] if i else 0, addrs[i + 1] if i + 1 < n else 0)
    return addrs

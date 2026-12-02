"""tests for match/src/sd_g_memxfer.c (tools/difftest.py; match/GUIDE.md says how they are written).

FUN_8c0618b8 starts a DMA of a block of G2 memory into the sound memory: the copy routine (FUN_8c02b450, which runs the
DMA) is a recorder (model.py's _Calls) that logs its arguments and returns the status the test chooses; the callback
given is a recorder too (it logs its argument). sdSysErrTrap records the error (the state's callback is not involved here).
The stack words of the copy routine (its two modes) are noted; the destination and the size are noted as they are."""
from model import _Calls

COPY = 0x8C02B450
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {'FUN_8c0618b8': 'the size is 0 or more once the checks have passed (a negative one is refused before), so the '
                             'game\'s add of 3 to a negative size (8C0618FC) never runs'}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def FUN_8c0618b8(t):
    k = _k('FUN_8c0618b8')
    t.ret = 'r0'
    # the copy routine's status: stored as the DMA status, whatever it is
    _Calls(t).replace(COPY, 'ppiiii', t.u32(0, 0xFFFF), 2)
    # the callback: a recorder (its argument noted), none (0) or -1 (not called)
    cb = _Calls(t).recorder('p', 0, 3)
    cb_arg = t.u32(0, 0xFFFFFFFF)
    cbs = (cb, 0, 0xFFFFFFFF)
    src = t.u32(0, 0x7FFFFFFF) & ~3
    off = t.u32(0, 0x800000)
    size = t.u32(0, 0x800000) & ~3
    if k % 6 == 0:
        off = t.u32(0xFF000000, 0xFFFFFFFF)              # a negative offset
    elif k % 6 == 1:
        size = t.u32(0x80000000, 0xFFFFFFFC) & ~3        # a negative size
    elif k % 6 == 2:
        src |= t.u32(1, 3)                                # a source not a multiple of 4
    elif k % 6 == 3:
        size |= t.u32(1, 3)                               # a size not a multiple of 4
    elif k % 6 == 4:
        off = 0x800000                                    # the offset and the size at their limits
        size = 0x800000
    elif k % 6 == 5 and k % 2 == 1:
        off = 0                                           # the offset and the size at zero
        size = 0
    return [src, off, size, cbs[(k // 6 + k) % 3] if k % 6 >= 4 else cbs[t.rng.randrange(3)], cb_arg]

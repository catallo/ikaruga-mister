"""tests for match/src/nj_palette.c (tools/difftest.py; match/GUIDE.md says how they are written).

Both routines run deep: njInitTextureErrStat, njSetPaletteBank and syMemCopy are the game's own code in both runs. The
texture state (nj_tex_state) is a buffer in the test's memory. njLoadPaletteData's inputs are the game's four palette
files (work/romfs/PAL_0.PVP to PAL_3.PVP, when extracted) and made-up chunks: each header field (the mode and its high
byte, the bank, the entry offset and count, the size) and the magic word take their values in turn, by the call's number."""
import struct
from pathlib import Path

M = 0xFFFFFFFF
STATE = 0x8C11ECC8                              # nj_tex_state
ROMFS = Path(__file__).resolve().parents[2] / 'work/romfs'
COUNTS, _REAL = {}, {}

# the instructions no run here reaches, with the reason (match/GUIDE.md): none
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _real(i):
    """the game's palette file i, or None when work/romfs does not have it"""
    if i not in _REAL:
        try:
            _REAL[i] = (ROMFS / f'PAL_{i}.PVP').read_bytes()
        except OSError:
            _REAL[i] = None
    return _REAL[i]


def _made(t, mode=2, mode_hi=0, bank=0, offset=0, entries=256, size=520, magic=b'PVPL'):
    """a chunk: magic, size (the body is size - 8 bytes, after the 16-byte header), mode (its low byte is read),
    bank, offset, entry count, and a body of junk (made by the test's random numbers, the same in both runs)"""
    body = bytes(t.rng.randrange(256) for _ in range(size - 8))
    return struct.pack('<4sIBBHHH', magic, size & M, mode & 0xFF, mode_hi & 0xFF,
                       bank & 0xFFFF, offset & 0xFFFF, entries & 0xFFFF) + body


# (the game's file i with some bytes changed at an offset) or (made-up fields)
CASES = (
    ('real', 0, []), ('real', 1, []), ('real', 2, []), ('real', 3, []),
    ('real', 0, [(10, b'\xff\xff')]),                       # bank -1: sign-extended into the bank
    ('real', 1, [(8, b'\x05\x77')]),                         # mode 5 with a high byte: only the low byte is read
    ('real', 2, [(12, b'\xff\x03'), (14, b'\x00\x00')]),    # offset 1023, entry count 0
    ('real', 3, [(0, b'PVPS')]),                            # not a PVPL chunk
    ('real', 1, [(4, b'\x09\x00\x00\x00')]),                # size 9: one colour byte
    ('made', dict(mode=0)), ('made', dict(mode=1, bank=1)), ('made', dict(mode=3, bank=0x3F)),
    ('made', dict(mode=4, bank=0x40)), ('made', dict(mode=5, bank=0x7FFF)), ('made', dict(mode=6, bank=0x8000)),
    ('made', dict(mode=7, bank=0xFFFF, offset=0xFFFF, entries=1024, size=0x808)),
    ('made', dict(mode=0x80, mode_hi=0x7F, bank=0x1234, size=0x408)),
    ('made', dict(magic=b'PVRT')), ('made', dict(magic=b'LPVP')), ('made', dict(magic=b'PVPM')),
    ('made', dict(magic=b'\0\0\0\0')),
    ('made', dict(mode=0xFF, mode_hi=0xFF, size=0x20, entries=0, offset=0)),
    ('made', dict(size=9, entries=0x8000)),
    ('made', dict(size=0x208, entries=0x8000, bank=2)),
)


def _build(t, case):
    """the chunk for one case: a game file (edited) or made up"""
    if case[0] == 'real':
        _, i, edits = case
        b = bytearray(_real(i) or _made(t))
        for off, val in edits:
            b[off:off + len(val)] = val
        return bytes(b)
    return _made(t, **case[1])


def njSetPaletteBank(t):
    """the bank's six bits into the texture word: the bank's high bits and the rest of the word kept"""
    k = _k('njSetPaletteBank')
    st = t.buf(0x40)
    t.poke32(STATE, st)
    banks = (0, 1, 0x3F, 0x40, 0x7F, 0xFFFFFFFF, 0x80000000, 0x12345678, 0x3F00, 0xFFFFFFC0, 0x1F5)
    return [banks[k % len(banks)]]


def njLoadPaletteData(t):
    """the chunk read into the palette: its colours to pl->palette (size - 8 bytes) and its fields to pl; 1, or -1 for
    a chunk that is not 'PVPL' (nothing is copied then)"""
    t.ret = 'r0'
    k = _k('njLoadPaletteData', len(CASES))
    data = _build(t, CASES[k])
    size = struct.unpack_from('<I', data, 4)[0]
    t.poke32(STATE, t.buf(0x40))
    dst = t.buf(max(size, 8) + 8)
    pl = t.words([dst, t.rng.getrandbits(32), t.rng.getrandbits(32)])
    return [t.bytes(data), pl]

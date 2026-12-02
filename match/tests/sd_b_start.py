"""tests for match/src/sd_b_start.c (tools/difftest.py; match/GUIDE.md says how they are written).

FUN_8c05ec34 starts the library (sdSysInit, which the test does not run: its recorder stores the state the test made
into sd_state, as the library's start would, and returns what the test chooses), then adds the vertical blank server to
the interrupt chain (syChainAddHandler, a recorder) and takes the version string's length (strlen, which runs as the
game's code). The error trap is a recorder. A call of the started library gives 0xD000002 with no start."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
SYS_INIT = 0x8C06498C
CHAIN_ADD = 0x8C02C14C
COUNTS = {}

UNREACHED = {}

SIGS = {'sdSysInit': 'iii>i', 'syChainAddHandler': 'ipii>i', 'strlen': 'p>i'}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _recorder_init(t, ret, st, cell):
    """sdSysInit replaced by code that notes its three arguments (in the log at cell, as model.py's recorders do),
    makes the library's state (st) the current one, then returns ret. The code is written as model.py's recorders are
    (a literal pool after the code), and entered by the jump replace() writes"""
    lits = []
    code = [('lit', 1, cell), 0x6012, 0xE204, 0x2022, 0x7004]         # log: the tag, then the arguments
    for m in (4, 5, 6):
        code += [0x6203 | (m << 4), 0x2022, 0x7004]                  # mov rm,r2; mov.l r2,@r0; add #4,r0
    code += [('lit', 2, st), ('lit', 3, STATE), 0x2322, 0x2102]      # sd_state = st; log pointer saved
    if ret > 0x7F:
        code += [('lit', 0, ret), 0x000B, 0x0009]
    else:
        code += [0x000B, 0xE000 | ret]
    if len(code) % 2:
        code.append(0x0009)
    out = []
    for i, x in enumerate(code):
        if isinstance(x, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(x[2])
            x = 0xD000 | x[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(x)
    rec = t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if SYS_INIT % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(SYS_INIT + i, x)


def FUN_8c05ec34(t):
    t.ret = 'r0'
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    k = _k('FUN_8c05ec34')
    c.replace(CHAIN_ADD, 'ipii', ret=(2, 5)[k % 2], tag=3)
    if k % 3 == 2:
        st = t.buf(0xD00)
        t.poke32(STATE, st)
        return []
    st = t.buf(0xD00)
    _recorder_init(t, (0, 0xD000001)[k % 2], st, c.cell)
    t.poke32(STATE, 0)
    return []

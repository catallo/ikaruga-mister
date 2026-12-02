"""tests for match/src/nlb_vblank.c (tools/difftest.py; match/GUIDE.md says how they are written).

The vertical blank's routines run on the library's state, which the test sets: the I/O boards' count, the test mode,
the coin counts and switches, the meters, the backup flag and the frame count. Callees beyond the file are recorders
(their results and what they write chosen by the test): the boards' reads (nlaJAMMAOldRead, nlaJAMMARead,
nlaJAMMAReadDouble, which write the coins), the ROM-DMA check, the total time (a hardware clock), the boot service's
credit routine, and the backup's saves. nlaJAMMAReadDouble's second coin array is on the stack, so its recorder is
hand-made (_stack_coin). nlaOldJAMMACoinCounter and the credit routines run as the game's own code."""
import struct

from model import _Calls

NODES, PRIMARY, TEST_MODE = 0x8C13CA8C, 0x8C13CA90, 0x8C13BACC
SW1, SW2, BUF = 0x8C13CA70, 0x8C13CA74, 0x8C13CA78
TIME, METER, PORTD = 0x8C13CA88, 0x8C13CA60, 0x8C13BAE8
BACKUP_FLAG = 0x8C14B588
STATE_METER = 0x8C13BE3C            # nla_credit_state.coin_meter (the state at 8C13BDD8, +0x64)
OLD_READ, READ, READ_DOUBLE = 0x8C074A50, 0x8C073D90, 0x8C073EBC
ROM_DMA, TOTAL_TIME, CREDIT_SERVICE = 0x8C071562, 0x8C0734CE, 0x8C0711BC
SAVE_CREDITS, SAVE_BACKUP = 0x8C072EF6, 0x8C0708BA

SIGS = {'FUN_8c074a50': 'ip-', 'FUN_8c073d90': 'ip-', 'FUN_8c073ebc': 'ip-ip-', 'FUN_8c071562': '',
        'FUN_8c0734ce': '', 'FUN_8c0711bc': 'pppi-p', 'FUN_8c072ef6': '', 'FUN_8c0708ba': ''}
UNREACHED = {}
COUNTS = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _asm(t, code):
    """SH-4 words in the test's memory: ints, and ('lit', reg, value) for mov.l of a value into reg (a literal
    after the code; the code is kept an even number of words)"""
    if len(code) % 2:
        code = code + [0x0009]
    lits, out = [], []
    for i, c in enumerate(code):
        if isinstance(c, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(c[2])
            c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(c)
    return t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))


def _jump(t, addr, target):
    """the routine at addr jumps to target (mov.l @(4,pc),r0; jmp @r0; nop; the address), as _Calls.replace does"""
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', target)):
        t.poke8(addr + i, x)


def _stack_coin(t, c, words):
    """FUN_8c073ebc: the recorder (sig 'ip-ip-', which logs its register arguments), writing the first coin array
    (r6, put) and the second (the sixth argument, on the stack at 4(r15)) first: words[0], words[1] ..."""
    rec = c.recorder('ip-ip-', 0, 9, put=((2, list(words)),))
    code = [0x53F1]                                     # mov.l @(4,r15),r3: the second coin array
    for k, w in enumerate(words):
        code += [('lit', 2, w), 0x1320 | k]             # mov.l w,r2; mov.l r2,@(4k,r3)
    code += [('lit', 0, rec), 0x402B, 0x0009]           # jmp to the logging recorder (r15 is the caller's)
    return _asm(t, code)


def _dump_coins(t, c, dump, sig, ret, tag):
    """a recorder (sig) that first copies the four words of the array on the stack at 0(r15) (the fifth argument)
    to dump, where the test compares them: a stack array is not noted by the recorder itself"""
    rec = c.recorder(sig, ret, tag)
    code = [0x63F2, ('lit', 1, dump)]                   # mov.l @r15,r3: the array; r1: dump
    for k in range(4):
        code += [0x5230 | k, 0x1120 | k]                # mov.l @(4k,r3),r2; mov.l r2,@(4k,r1)
    code += [('lit', 0, rec), 0x402B, 0x0009]
    return _asm(t, code)


def nlaOldJAMMACoinCounter(t):
    """the meters: counts from below zero to above six, each with its coin count (zero or not), and the output
    port's byte set to anything (the routine clears it). The meters' own routine (nlaGetCoinMeterCount) runs as
    the game's"""
    r = t.rng
    for i in range(4):
        t.poke32(METER + 4 * i, r.choice((-2, -1, 0, 1, 3, 6, 7, 12, 14)))
        t.poke32(STATE_METER + 4 * i, r.choice((0, 0, 1, 2)))
    t.poke8(PORTD, r.randrange(256))
    t.poke32(METER + 16, r.choice((0, 7, 12)))          # the word past the meters (a bug's fifth meter)
    t.poke32(STATE_METER + 16, r.choice((0, 1)))
    t.ret = None
    return []


def nlaVblankFunction(t):
    """each case of the boards (none, one, two, more), the test mode or not, the credit service's backup flag, the
    coins counted and the switches; the frame count and the meters are set"""
    r = t.rng
    k = _k('nlaVblankFunction')
    nodes = (0, 1, 2, 3)[k % 4]
    primary = r.randrange(4)
    c = _Calls(t)
    coin_words = [r.randrange(4) for _ in range(2)]     # a board's read sets two chutes; the others stay as zeroed
    c.replace(OLD_READ, 'ip-', 0, 1, put=((1, [r.getrandbits(8)]), (2, coin_words)))
    c.replace(READ, 'ip-', 0, 2, put=((1, [r.getrandbits(8)]), (2, coin_words)))
    c.replace(ROM_DMA, '', k % 2, 3)
    c.replace(TOTAL_TIME, '', 0, 4)
    dump = t.buf(16)
    _jump(t, CREDIT_SERVICE, _dump_coins(t, c, dump, 'pppi-p', r.randrange(4), 5))
    c.replace(SAVE_CREDITS, '', 0, 6)
    c.replace(SAVE_BACKUP, '', 0, 7)
    _jump(t, READ_DOUBLE, _stack_coin(t, c, [r.randrange(4) for _ in range(4)]))
    t.poke32(NODES, nodes)
    t.poke32(PRIMARY, primary)
    t.poke32(TEST_MODE, 1 if k % 5 == 4 else 0)
    t.poke32(SW1, r.getrandbits(8))
    t.poke32(SW2, r.getrandbits(8))
    for i in range(4):
        t.poke32(BUF + 4 * i, r.choice((0, 0, 1, 2)))
    t.poke32(BACKUP_FLAG, r.choice((0, 1, 2)))
    t.poke32(TIME, 15 + 16 * r.randrange(16))     # the frame count at a 16th frame: the total time is written
    for i in range(4):
        t.poke32(METER + 4 * i, r.choice((-1, 0, 3, 7, 12)))
        t.poke32(STATE_METER + 4 * i, r.choice((0, 1)))
    t.ret = None
    return []


def nlaUpdateSystemBackup(t):
    """the test mode or not, the backup flag set or not, the ROM-DMA running or not, the frame count at its
    16th frame or not"""
    r = t.rng
    k = _k('nlaUpdateSystemBackup')
    c = _Calls(t)
    c.replace(ROM_DMA, '', k % 3 == 0, 1)                  # 0 (not running) on most calls, 1 on some
    c.replace(TOTAL_TIME, '', 0, 2)
    c.replace(SAVE_CREDITS, '', 0, 3)
    c.replace(SAVE_BACKUP, '', 0, 4)
    t.poke32(TEST_MODE, 1 if k % 6 == 5 else 0)
    t.poke32(BACKUP_FLAG, r.choice((0, 1, 2)))
    t.poke32(TIME, r.choice((15 + 16 * r.randrange(16), r.randrange(256))))
    t.ret = None
    return []

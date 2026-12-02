"""tests for match/src/nlc_jamma_init.c (tools/difftest.py; match/GUIDE.md says how they are written).

The Maple bus's routines (the requests, the acknowledges, the auto-command entries, the old JAMMA's start and read)
touch the hardware, so they are recorders (their log is compared, what they return is the test's) or, where the
routine is asked for an acknowledge again and again, a small piece of code (_seq) that returns one acknowledge for
the first M calls and another after them, with M and the two in the test's memory. kmWaitVBlank (the vertical blank)
is a stub that returns at once. Everything else runs deep: the board search, the checks of a board's functions, the
coin reads and the start-up, with the library's tables as the test sets them. The cases are taken by a counter."""
import struct

from model import _Calls

INFO = 0x8C13CA94                  # nlaJAMMAInfo, 0xAC a node
NODES = 0x8C13CA8C                 # nlaJAMMANodes
KMWAIT = 0x8C034540                # kmWaitVBlank
COINOLD = 0x8C14B1A8
SIGS = {'FUN_8c072994': 'iii-', 'nlaJAMMAAcknowledgeRequest': 'i', 'FUN_8c072a82': 'i>p', 'nlaJAMMAResetRequest': '',
        'nlaJAMMAAcknowledge2': 'iiip>p', 'nlaJAMMAAcknowledge2Double': 'iiip>p', 'FUN_8c072c2a': 'iip', 'FUN_8c072cb0': 'iii-',
        'FUN_8c074c94': '', 'FUN_8c074a50': 'i--', 'kmWaitVBlank': ''}
UNREACHED = {'nlaJAMMAFunctionCheck': "the functions list's loop ends at a zero type (the while), so the switch's "
                                       "case 0x00 (a break) is never reached: its one jump is dead"}
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c


def _asm(t, code):
    """SH-4 words in the test's memory: ints, and ('lit', reg, value) for a mov.l of a value into reg (the literal
    pool follows the code; the code is kept an even number of words)"""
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


def _calls(t, size=0x4000):
    """a _Calls with a log of size bytes (the requests' log is long)"""
    c = _Calls.__new__(_Calls)
    c.t = t
    c.cell = t.words([t.buf(size)])
    return c


def _stub_wait(t):
    """kmWaitVBlank (the vertical blank is the hardware's): a recorder, so the number of waits is compared"""
    _calls(t).replace(KMWAIT, '', 0)


def _seq(t, m, a, b):
    """FUN_8c072a82 (the acknowledge): returns a for its first m calls, then b. The counter is the test's (its
    cell), and the code computes the result without a branch: r4 = a if m > old, else b"""
    cell = t.words([0])
    mcell = t.words([m])
    code = [('lit', 1, cell), 0x6212,              # mov.l @r1,r2        r2 = the calls so far
            0x6523, 0x7501, 0x2152,                # mov r2,r5; add #1,r5; mov.l r5,@r1
            ('lit', 3, mcell), 0x6332,             # mov.l mcell,r3; mov.l @r3,r3    r3 = m
            0x3326, 0x0329, 0x633B,                # cmp/hi r2,r3 (m > old); movt r3; neg r3,r3   (mask)
            ('lit', 4, a), 0x2439,                 # mov.l a,r4; and r3,r4
            ('lit', 6, b), 0x6737, 0x2679,         # mov.l b,r6; not r3,r7; and r7,r6
            0x246B, 0x6043, 0x000B, 0x0009]        # or r6,r4; mov r4,r0; rts; nop
    return _asm(t, code)


def _ack(t, node, ack_status, status, sense, report, packet, data):
    """an acknowledge in memory: the 9 header bytes (RequestID, SenseStatus, AckNode, AckStatus, PacketByte, SyncCode,
    Node, Byte, Status), the report, and the data (the packet's bytes after the report). Byte is the data's count + 3"""
    r = t.rng
    body = bytes([report]) + bytes(data)
    hdr = bytes([0, sense, node, ack_status, len(body) + 1, 0, node, len(data) + 3, status])
    return t.bytes(hdr + body + bytes(r.randrange(256) for _ in range(16)))


def _records(r, k=0, coin=None):
    """a functions list: a record (type, p1, p2, p3) for each of the types the check handles, in a random order,
    then the zero that ends it. Each value is zero or not by the bits of k (so the calls take every combination of
    zero and non-zero that the checks test: a screen's three values, a switch's two); coin: the coin chute's count
    to give (type 2), else random"""
    types = [1, 2, 3, 4, 5, 6, 0x10, 0x11, 0x12, 0x14, 0x15, 0x16]
    r.shuffle(types)
    out = []
    for idx, ty in enumerate(types):
        vals = []
        for j in range(3):
            bit = (k >> ((idx + j) % 5)) & 1
            vals.append(0 if bit else r.randrange(1, 9 if j == 0 else 20 if j == 1 else 4))
        if ty == 1:                                  # a switch: the byte count's divisions at their edges
            vals[1] = (0, 1, 8, 9, 16, 17)[(k // 3) % 6]
        if ty == 6:                                  # a screen: every combination of zero and not, in turn
            vals = list([(1, 1, 1), (0, 1, 1), (1, 0, 1), (1, 1, 0)][k % 4])
        if ty == 2 and coin is not None:
            vals[0] = coin
        out += [ty] + vals
    return out + [0]


def nlaCoinGetAll_case(t):
    """the start's coin read: one board with coins (the others none), whose acknowledge is missing, bad in its
    report or status, or good (after the first tries, see _seq)"""
    r = t.rng
    k = _k('Coin') % 4
    nodes = r.randrange(1, 32)
    n = r.randrange(1, nodes + 1)
    t.poke32(NODES, nodes)
    for i in range(1, 32):
        t.poke8(INFO + 0xAC * i + 151, r.randrange(1, 6) if i == n else 0)
    coins = [r.randrange(256) for _ in range(8)]
    good = _ack(t, n, 0, 1, 0, 1, 4, coins)
    bad_report = _ack(t, n, 0, 1, 0, 2, 4, coins)
    bad_status = _ack(t, n, 1, 1, 0, 1, 4, coins)
    a, m = [0, bad_report, bad_status, good][k], [1, 1, 1, 0][k]
    _stub_wait(t)
    c = _calls(t)
    c.replace(0x8C072994, 'iii-', 0, mem=[(3, 2, 0, 1, 'b')])
    c.replace(0x8C072A4C, 'i', 0)
    _jump(t, 0x8C072A82, _seq(t, m, a, good))
    t.ret = None
    return []


def nlaCoinGetAll(t):
    return nlaCoinGetAll_case(t)


def nlaJAMMASearchNodes(t):
    """the search's four outcomes: a bad acknowledge (-1), a missing one (-2), the 31 boards all answering (0), and
    a board whose SENSE line is at 0 V after some (its address)"""
    r = t.rng
    k = _k('Search') % 4
    good = _ack(t, 0, 0, 1, 0, 1, 4, [0, 0, 0, 0])
    bad = _ack(t, 0, 1, 1, 0, 1, 4, [0, 0, 0, 0])
    sense = _ack(t, 0, 0, 1, 0x8E, 1, 4, [0, 0, 0, 0])
    _stub_wait(t)
    c = _calls(t)
    c.replace(0x8C07291A, '', 0)
    c.replace(0x8C072994, 'iii-', 0, mem=[(3, 2, 0, 1, 'b')])
    c.replace(0x8C072A4C, 'i', 0)
    if k == 0:
        _jump(t, 0x8C072A82, _seq(t, 1, bad, 0))
    elif k == 1:
        _jump(t, 0x8C072A82, _seq(t, 0, 0, 0))
    elif k == 2:
        _jump(t, 0x8C072A82, _seq(t, 40, good, 0))
    else:
        _jump(t, 0x8C072A82, _seq(t, r.randrange(0, 31), good, sense))
    t.ret = 'r0'
    return []


def nlaJAMMAFunctionCheck(t):
    """one board's check: the acknowledges are good for the first m requests (0 to 5: all five) and missing after,
    so each of the five checks fails in turn, or all pass; the board's functions list is all the types"""
    r = t.rng
    k = _k('Func')
    m = k // 3 % 5 if k % 3 == 0 else 5                 # 5: all five pass; else the m-th request on fails
    node = r.randrange(31)
    recs = _records(r, k)
    ack = _ack(t, node, 0, 1, 0, 1, 0, recs)
    _stub_wait(t)
    c = _calls(t)
    c.replace(0x8C072994, 'iii-', 0, mem=[(3, 1, 0, 1, 'b')])
    c.replace(0x8C072A4C, 'i', 0)
    _jump(t, 0x8C072A82, _seq(t, m, ack, 0))
    t.ret = 'r0'
    return [node]


def nlaJAMMAInit(t):
    """the start: no boards (the old JAMMA), one, two, or three (checked, not read). The acknowledges are the search's
    (the SENSE line at 0 V after m boards) and then good ones for the board whose coins are given"""
    r = t.rng
    k = _k('Init') % 4
    m = (93, 0, 1, 2)[k]
    nodes = 0 if k == 0 else m + 1
    n = r.randrange(1, nodes + 1) if nodes else 1
    nonsense = _ack(t, n, 0, 1, 0, 1, 40, _records(r, coin=r.randrange(1, 5)))
    sense = _ack(t, n, 0, 1, 0x8E, 1, 40, _records(r, coin=r.randrange(1, 5)))
    _stub_wait(t)
    c = _calls(t)
    c.replace(0x8C07291A, '', 0)
    c.replace(0x8C072994, 'iii-', 0)
    c.replace(0x8C072A4C, 'i', 0)
    c.replace(0x8C072A94, 'iiip>p', 0)
    c.replace(0x8C072B70, 'iiip>p', 0)
    c.replace(0x8C072C2A, 'iip', 0)
    c.replace(0x8C072CB0, 'iii-', 0)
    c.replace(0x8C074C94, '', 0)
    c.replace(0x8C074A50, 'i--', 0)
    _jump(t, 0x8C072A82, _seq(t, m, nonsense, sense))
    t.ret = None
    return []


def jammaAccessWait(t):
    """two vertical blanks (the stub returns at once, as it does for the vertical blank)"""
    _stub_wait(t)
    t.ret = None
    return []

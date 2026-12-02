"""tests for match/src/nlc_jamma_ack.c (tools/difftest.py; match/GUIDE.md says how they are written).

The acknowledge's routines run deep: the command handlers they call (the table at 8C0DD574, the library's own
routines in the game's image) are run too, and parse the report the test builds. The state is the library's: the
boards' information, input, index, added and automatic commands, coin counts and error counters, which the test
sets. No callee touches the hardware. The cases are taken in turn by a counter (each routine's 25 calls take every
case): the one-byte commands 0x11 to 0x13 and 0x24 (their handler reads one report byte, and a data byte unless the
report is 2), reports other than 1 (errors), acknowledges (none, a bad ACK or command status, no packet, the wrong
node), and the coin and switch reports (no index, a bad report, busy coins, a count above the decrement limit with
and without its flag, a count that rises or stays)."""

INFO = 0x8C13CA94                   # nlaJAMMAInfo, 0xAC bytes a node
INPUT = 0x8C13DF68                  # nlaJAMMAInput, 0x200 a node
INDEX = 0x8C141D68                  # nlaJAMMAAcknowledgeIndex, 0x400 a node (256 pointers)
ADDBYTES = 0x8C149968               # nlaJAMMAAddCommandBytes
RECENT = 0x8C14A9E8                 # nlaJAMMARecentAutoCommand, 0x40 a node
COIN_OLD = 0x8C14B1A8               # nlaJAMMACoinOld [31][4]
COIN_FLG = 0x8C14B398               # nlaJAMMACoinFlg [31][4]

SIGS = {}
UNREACHED = {}

CMDS = (0x11, 0x12, 0x13, 0x24)     # one-byte commands whose handler reads a report byte (and a data byte)
COUNTS = {}


def _k(name):
    """the number of this call of the routine's test: the case is taken from it, so 25 calls take every case"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c


def _report(r, n_cmds):
    """a report for n_cmds commands of CMDS: (the command bytes, the answer bytes). Each answer is a report byte
    (1 is OK, 2 to 4 are errors), and a data byte unless the report is 2"""
    cmds, rep = [], []
    for _ in range(n_cmds):
        cmds.append(r.choice(CMDS))
        x = 1 if r.random() < 0.8 else r.choice((2, 3, 4))
        rep.append(x)
        if x != 2:
            rep.append(r.randrange(256))
    return cmds, rep


def _ack(t, node, ack_node, ack_status, status, rep, packet):
    """an NLA_JAMMA_ACKNOWLEDGE in memory: its 9 header bytes (RequestID, SenseStatus, AckNode, AckStatus,
    PacketByte, SyncCode, Node, Byte, Status), then the report (packet bytes, with junk after it)"""
    r = t.rng
    hdr = bytes([0, 0x8E, ack_node, ack_status, packet, 0, node, len(rep) + 2, status])
    body = bytes(rep[:packet]) + bytes(r.randrange(256) for _ in range(max(0, packet - len(rep)) + 8))
    return t.bytes(hdr + body)


def nlaJAMMAMakeAcknowledgeIndex(t):
    """no command (the first byte 0: not indexed), or commands whose answers are indexed; one answer in error"""
    r = t.rng
    node = r.randrange(31)
    k = _k('MakeAck')
    if k % 4 == 0:
        com = t.bytes(bytes([0]))                   # no command: nothing is indexed
        byte = r.randrange(4)
        ack = t.buf(16)
    else:
        cmds, rep = _report(r, 1 + k % 3)
        if k % 4 == 3 and rep:
            rep[0] = r.choice((2, 3, 4))            # an answer in error: the indexing fails
        com = t.bytes(bytes(cmds))
        ack = t.bytes(bytes(rep) + bytes(r.randrange(256) for _ in range(8)))
        byte = len(rep) if k % 5 else r.randrange(0, 12)
    t.ret = 'r0'
    return [node, byte, ack, com]


def nlaJAMMAKeepCommandHead(t):
    """the node's recent command: the bytes given, then its automatic command (0 to 32 bytes each)"""
    r = t.rng
    node = r.randrange(31)
    t.poke32(0x8C14A58C + 4 * node, r.randrange(33))
    for i in range(32):
        t.poke8(0x8C14A608 + 0x20 * node + i, r.randrange(256))
    n = r.randrange(33)
    com = t.bytes(bytes(r.randrange(256) for _ in range(max(n, 1))))
    t.ret = None
    return [node, n, com]


def _acknowledge(t, node, inf_node):
    """the acknowledge's arguments for the checks: a case per call (see the module's note), with the command
    bytes the node was sent (RECENT) for the indexing"""
    r = t.rng
    k = _k('Ack')
    inf = INFO + 0xAC * node
    cmds, rep = _report(r, 1 + k % 3)
    for i in range(0x40):
        t.poke8(RECENT + 0x40 * node + i, 0)
    for i, c in enumerate(cmds):
        t.poke8(RECENT + 0x40 * node + i, c)
    case = k % 6
    if case == 0:
        ack = 0                                     # no acknowledge at all
    else:
        ack_status = 0 if case != 1 else r.randrange(1, 7)
        status = 1 if case != 2 else r.choice((2, 3, 4))
        packet = 0 if case == 3 else len(rep)
        ack_node = node if case != 4 else r.randrange(31)
        if case == 5 and (k // 6) % 2 == 1 and rep:
            rep[0] = r.choice((2, 3, 4))            # the indexing of the report fails
        ack = _ack(t, node, ack_node, ack_status, status, rep, packet)
    return inf, ack


def nlaJAMMAAcknowledgeCheckSub(t):
    """the checks of an acknowledge and its copy into the node's input (see _acknowledge)"""
    node = t.rng.randrange(31)
    inf, ack = _acknowledge(t, node, node)
    t.ret = 'r0'
    return [node, inf, ack]


def nlaJAMMAAcknowledgeCheckSub2(t):
    """the same checks, without the copy"""
    node = t.rng.randrange(31)
    inf, ack = _acknowledge(t, node, node)
    t.ret = 'r0'
    return [node, inf, ack]


def nlaJAMMACheckCoinCount(t):
    """no index (-1), a bad report, or four chutes, each in turn of: busy, zero, a count above the decrement limit
    with the flag clear and set, a count that rose, and one that stayed the same"""
    r = t.rng
    node = r.randrange(31)
    k = _k('Coin')
    inf = INFO + 0xAC * node
    t.poke8(inf + 151, 4 + k % 2)                   # Coin: four or five chutes (the fifth is not read)
    if k % 3 == 0:
        t.poke32(INDEX + 0x400 * node + 0x21 * 4, 0xFFFFFFFF)
    else:
        off = r.randrange(0, 40)
        t.poke32(INDEX + 0x400 * node + 0x21 * 4, off)
        t.poke8(INPUT + 0x200 * node + off, 2 if k % 3 == 1 else 1)
        for i in range(4):
            kind = (k + i) % 6
            v = {0: 0x4000 | r.randrange(0x1000), 1: 0, 2: r.randrange(0x1001, 0x10000),
                 3: r.randrange(0x1001, 0x10000), 4: r.randrange(1, 0x1001),
                 5: r.randrange(1, 0x1001)}[kind]
            t.poke8(INPUT + 0x200 * node + off + 1 + 2 * i, (v >> 8) & 0xFF)
            t.poke8(INPUT + 0x200 * node + off + 2 + 2 * i, v & 0xFF)
            old = {0: 0, 1: 0, 2: r.randrange(1, 0x1001), 3: 0, 4: v - 1 if v > 1 else 0, 5: v}[kind]
            t.poke32(COIN_OLD + 0x10 * node + 4 * i, old)
            t.poke32(COIN_FLG + 0x10 * node + 4 * i, 1 if kind == 3 else 0)
    t.poke32(ADDBYTES + 4 * node, 4 * r.randrange(0, 6))
    coinin = t.words([r.randrange(4) for _ in range(4)])
    t.ret = 'r0'
    return [node, inf, coinin]


def nlaJAMMACheckServiceButton(t):
    """no index (-1), a bad report, or the players' bytes (one to four players, 1 to 4 bytes a player) with the
    service bit set or not"""
    r = t.rng
    node = r.randrange(31)
    k = _k('Service')
    inf = INFO + 0xAC * node
    t.poke8(inf + 148, 1 + k % 5)                   # Switch[0]: the players (1 to 5)
    t.poke8(inf + 150, 1 + k % 4)                   # Switch[2]: the bytes a player (1 to 4)
    if k % 4 == 0:
        t.poke32(INDEX + 0x400 * node + 0x20 * 4, 0xFFFFFFFF)
    else:
        off = r.randrange(0, 40)
        t.poke32(INDEX + 0x400 * node + 0x20 * 4, off)
        t.poke8(INPUT + 0x200 * node + off, 1 if k % 4 != 1 else 2)
        for i in range(2 + 5 * 4):
            t.poke8(INPUT + 0x200 * node + off + 1 + i, r.randrange(256))
    servsw = t.words([r.getrandbits(32)])
    t.ret = None
    return [node, inf, servsw]

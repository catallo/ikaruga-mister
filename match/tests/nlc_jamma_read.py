"""tests for match/src/nlc_jamma_read.c (tools/difftest.py; match/GUIDE.md says how they are written).

The request's acknowledges (nlaJAMMAAcknowledge2 and nlaJAMMAAcknowledge2Double) are the
Maple bus's: they touch the hardware, so they are recorders (their log is compared, and the acknowledge they return
is the test's: a buffer the test builds, or 0 for none). Everything else runs deep: the commands kept, the
acknowledge's checks and the reads of the coins and switches (nlc_jamma_ack.c's routines). The cases come from a
counter, so the 25 calls take each: no acknowledge, a bad acknowledge, a wrong node, a bad report, a good one (and,
for two boards, a bad second acknowledge). The commands are the one-byte ones of nlc_jamma_ack.py."""
from model import _Calls

INFO = 0x8C13CA94                  # nlaJAMMAInfo, 0xAC a node
INPUT = 0x8C13DF68                 # nlaJAMMAInput, 0x200 a node
ADDBYTES = 0x8C149968              # nlaJAMMAAddCommandBytes
ADDCMD = 0x8C1499E4                # nlaJAMMAAddCommand, 0x20 a node
AUTO_BYTES = 0x8C14A58C            # nlaJAMMAAutoCommandBytes
AUTO = 0x8C14A608                  # nlaJAMMAAutoCommand, 0x20 a node
DOUBLE = 0x8C14B58C                # nlaJAMMADoubleCommand

ACK2, ACK2_DOUBLE = 0x8C072A94, 0x8C072B70

SIGS = {'nlaJAMMAAcknowledge2': 'iiip>p', 'nlaJAMMAAcknowledge2Double': 'iiip>p'}
UNREACHED = {}
CMDS = (0x11, 0x12, 0x13, 0x24)
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c


def _ack(t, node, ack_node, ack_status, status, rep, packet):
    """an acknowledge's 9 header bytes and its report, as nlc_jamma_ack.py builds one"""
    r = t.rng
    hdr = bytes([0, 0x8E, ack_node, ack_status, packet, 0, node, len(rep) + 2, status])
    return hdr + bytes(rep[:packet]) + bytes(r.randrange(256) for _ in range(max(0, packet - len(rep)) + 8))


def _answers(r, n):
    """n one-byte commands and their answers (see nlc_jamma_ack.py's _report)"""
    cmds, rep = [], []
    for _ in range(n):
        cmds.append(r.choice(CMDS))
        x = 1 if r.random() < 0.8 else r.choice((2, 3, 4))
        rep.append(x)
        if x != 2:
            rep.append(r.randrange(256))
    return cmds, rep


def _board(t, node, k, cmds, rep, pad=0):
    """one board's acknowledge for a case k (0: none, 1: bad ACK, 2: bad status, 3: no packet, 4: wrong node,
    5: a report in error), and its bytes; returns (node's ack status, the acknowledge's bytes or None)"""
    r = t.rng
    ack_status = 0 if k != 1 else r.randrange(1, 7)
    status = 1 if k != 2 else r.choice((2, 3, 4))
    packet = 0 if k == 3 else len(rep) + pad      # the packet: the report and pad (the second board's place)
    ack_node = node if k != 4 else (node + 1) % 31
    rep = list(rep)
    if k == 5 and rep:
        rep[0] = r.choice((2, 3, 4))
    return _ack(t, node, ack_node, ack_status, status, rep, packet)


def _set_cmds(t, node, cmds):
    """the node's added commands (its request) and no automatic one"""
    t.poke32(ADDBYTES + 4 * node, len(cmds))
    t.poke32(AUTO_BYTES + 4 * node, 0)
    for i, c in enumerate(cmds):
        t.poke8(ADDCMD + 0x20 * node + i, c)


def nlaJAMMARead(t):
    """one board: no acknowledge, a bad one, the wrong node, a report in error, or a good one"""
    r = t.rng
    node = r.randrange(31)
    k = _k('Read') % 7                 # 0: none; 1 to 5: _board's bad cases; 6: good
    cmds, rep = _answers(r, 1 + _k('ReadN') % 3)
    _set_cmds(t, node, cmds)
    inf = INFO + 0xAC * node
    if k == 0:
        ack = 0
    else:
        ack = t.bytes(_board(t, node, k % 6, cmds, rep))
    c = _Calls(t)
    c.replace(ACK2, 'iiip>p', ack)
    t.ret = None
    return [node, t.words([r.getrandbits(32)]), t.words([r.randrange(4) for _ in range(4)])]


def nlaJAMMAMakeDoubleCommand(t):
    """the two boards' added commands (0 to 3 bytes each) put together, with their node numbers"""
    r = t.rng
    node1 = r.randrange(31)
    node2 = (node1 + 1 + r.randrange(30)) % 31
    for node in (node1, node2):
        cmds, _ = _answers(r, r.randrange(0, 4))
        _set_cmds(t, node, cmds)
    t.ret = 'r0'
    return [node1, node2]


def nlaJAMMAReadDouble(t):
    """the two boards in one request: the cases of nlaJAMMARead for the first board, then for the second"""
    r = t.rng
    node1 = r.randrange(31)
    node2 = (node1 + 1 + r.randrange(30)) % 31
    k = _k('Double') % 7               # 0: none; 1: the first bad (ACK); 2: the second bad (status); 3: the first
                                       # wrong node; 4: the first report in error; 5: the second no packet; 6: good
    cmds1, rep1 = _answers(r, 1 + r.randrange(3))
    cmds2, rep2 = _answers(r, 1 + r.randrange(3))
    _set_cmds(t, node1, cmds1)
    _set_cmds(t, node2, cmds2)
    if k == 0:
        ack = 0
    else:
        bad1 = {1: 1, 3: 4, 4: 5}.get(k, 0)
        bad2 = {2: 2, 5: 3}.get(k, 0)
        # the second acknowledge is at the first's PacketByte + 3, which is past the first's report (pad 6)
        first = _board(t, node1, bad1, cmds1, rep1, 6)
        second = _board(t, node2, bad2, cmds2, rep2, 6)
        # the second acknowledge follows the first's packet and 3 bytes on (ReadDouble's ack + PacketByte + 3)
        buf = bytearray(r.randrange(256) for _ in range(400))
        buf[0:len(first)] = first
        off = first[4] + 3
        buf[off:off + len(second)] = second
        ack = t.bytes(bytes(buf))
    c = _Calls(t)
    c.replace(ACK2_DOUBLE, 'iiip>p', ack)
    t.ret = None
    return [node1, t.words([r.getrandbits(32)]), t.words([r.randrange(4) for _ in range(4)]),
            node2, t.words([r.getrandbits(32)]), t.words([r.randrange(4) for _ in range(4)])]

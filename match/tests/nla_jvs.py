"""tests for match/src/nla_jvs.c (tools/difftest.py; match/GUIDE.md says how they are written). The JVS transmit
(FUN_8c025e34, the hardware) is a recorder here: it notes the packet (its bytes, the count) and gives back the next
of the values the test chose, so a busy one (-1) is sent again. The hook (DAT_8c13bfb0) is a recorder or none."""
import re
import struct

from model import _Calls

TRANSMIT = 0x8C025E34
PORT0 = 0x8C11739C                  # FUN_8c0242f8(0): the port record; its reply pointer is at +8
PORT0_REPLY = PORT0 + 8
HOOK = 0x8C13BFB0
DIRC, BAE8, BAE9, BAEA = 0x8C13BAEB, 0x8C13BAE8, 0x8C13BAE9, 0x8C13BAEA
INPUT = 0x8C13BAD8                  # nlaInput6149: the 16 bytes a reply gives
STATE_PTR = 0x8C13BAF0              # DAT_8c13baf0: the packet state's buffer pointer
STATE = 0x8C13BECC                  # the 56 words
IDCODE = 0x8C13C9DC
CALL_MARK = 0x8C13C8CC

# the instructions no run here reaches, with the reason (match/GUIDE.md): the game's packet count is (n + 3 when n is
# negative) >> 2 + 1, and n is a packet's byte count, never negative: the 'add #3' is never taken
_NEG = 'the packet\'s byte count is never negative (it is a fixed size or the command\'s 7 or 8 bytes plus a length of 0 to 12), so the count\'s correction for a negative n (add #3) never runs'
UNREACHED = {'nlaJAMMAResetRequest': _NEG, 'nla_jvs_cmd17': _NEG, 'nlaJAMMAAcknowledge2': _NEG,
             'nlaJAMMAAcknowledge2Double': _NEG, 'nla_jvs_cmd13': _NEG, 'nla_jvs_coin_read': _NEG}


def _recorder_seq(t, sig, values, tag):
    """the transmit: notes its arguments as _Calls.recorder does, then gives back the next of values (words), the
    last one again after them. The jump the test writes at the transmit is _Calls.replace's."""
    c = _Calls(t)
    cur = t.words([t.words(values)])                    # the cell holds the address of the next value
    code = [('lit', 1, c.cell), 0x6012, 0xE200 | tag & 0x7F, 0x2022, 0x7004]
    ni = nf = 0
    for k in re.findall(r'b\d+|[ipch-]', sig.split('>')[0]):
        if k[0] == 'b':                                 # a pointer to that many bytes: what it points to
            code += [0x6303 | (4 + ni) << 4] if ni < 4 else [0x53F0 | (ni - 4)]
            n = int(k[1:])
            code += [0x6236, 0x2022, 0x7004] * (n // 4)
            code += [0x6234, 0x622C, 0x2022, 0x7004] * (n % 4)
            ni += 1
            continue
        if k == '-':
            ni += 1
            continue
        code += [0x6203 | (4 + ni) << 4] if ni < 4 else [0x52F0 | (ni - 4)]
        if k in 'ch':
            code += [0x622C if k == 'c' else 0x622D]
        code += [0x2022, 0x7004]
        ni += 1
    code += [0x2102]                                    # the log's cursor back
    code += [('lit', 1, cur), 0x6212, 0x6022, 0x7204, 0x2122, 0x000B, 0x0009]   # the next value into r0; rts
    if len(code) % 2:
        code.append(0x0009)
    lits, out = [], []
    for i, x in enumerate(code):
        if isinstance(x, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(x[2])
            x = 0xD000 | x[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(x)
    rec = t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if TRANSMIT % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(TRANSMIT + i, x)


def _transmit(t, sig, values, tag=1):
    _recorder_seq(t, sig, values, tag)


def _reply(t, n=64, nul=None):
    """the reply the port record points to: n random bytes (a NUL at index nul, if given)"""
    data = bytearray(t.rng.randrange(1, 256) for _ in range(n))
    if nul is not None:
        data[nul] = 0
    addr = t.bytes(bytes(data))
    t.poke32(PORT0_REPLY, addr)
    return addr


def _bytes12(t):
    return t.bytes(bytes(t.rng.randrange(256) for _ in range(12)))


def _busy(t):
    """the poll's transmits: busy once (-1), then an answer"""
    return [0xFFFFFFFF, t.rng.randrange(1, 9)]


def nla_jvs_word_at_bafc(t):
    t.poke32(0x8C13BAFC, t.words([t.rng.randrange(1 << 32)]))
    t.ret = 'r0'
    return []


def nla_set_up_settings(t):
    c = _Calls(t)
    c.replace(0x8C0711DC, 'p', 0, 1)
    c.replace(0x8C0711EA, 'p', 0, 2)
    c.replace(0x8C072F60, 'ii', 0, 3)
    return []


def nla_jvs_init_hooks(t):
    r = t.rng
    t.poke32(CALL_MARK, r.randrange(256))
    c = _Calls(t)
    if r.random() < 0.7:
        t.poke32(HOOK, c.recorder('', 0, 1))
    else:
        t.poke32(HOOK, 0)
    return []


def nlaJAMMAResetRequest(t):
    r = t.rng
    for a in (DIRC, BAE8, BAE9, BAEA):
        t.poke8(a, r.randrange(256))
    _transmit(t, 'iiiib11i>i', [r.randrange(4)])
    return []


def nla_jvs_cmd17(t):
    r = t.rng
    for a in (DIRC, BAE8, BAE9, BAEA):
        t.poke8(a, r.randrange(256))
    n = r.choice((-1, 0, 1, 5, 12, 12, 13))
    _transmit(t, 'iiiib%dib' % max(8 + n, 8) if False else 'iiiib%di>i' % max(8 + n, 8), [r.randrange(4)])
    t.ret = 'r0'
    return [r.randrange(256), r.randrange(256), n, _bytes12(t)]


def nlaJAMMAAcknowledgeRequest(t):
    _transmit(t, 'iiiib4i', [t.rng.randrange(4)])
    return [t.rng.randrange(256)]


def nla_jvs_reply_data(t):
    _reply(t)
    t.ret = 'r0'
    return []


def nlaJAMMAAcknowledge2(t):
    r = t.rng
    for a in (DIRC, BAE8, BAE9, BAEA):
        t.poke8(a, r.randrange(256))
    _reply(t)
    n = r.choice((-1, 0, 1, 5, 12, 12, 13))
    _transmit(t, 'iiiib%di>i' % max(8 + n, 8), [r.randrange(1, 9)])
    t.ret = 'r0'
    return [r.randrange(256), r.randrange(256), n, _bytes12(t)]


def nlaJAMMAAcknowledge2Double(t):
    r = t.rng
    for a in (DIRC, BAE8, BAE9, BAEA):
        t.poke8(a, r.randrange(256))
    _reply(t)
    n = r.choice((-1, 0, 1, 5, 12, 12, 13))
    _transmit(t, 'iiiib%di>i' % max(7 + n, 7), [r.randrange(1, 9)])
    t.ret = 'r0'
    return [r.randrange(256), r.randrange(256), n, _bytes12(t)]


def nla_jvs_cmd13(t):
    # the whole of the transmitted words is compared (the packet's zeroed rest included)
    n = t.rng.randrange(0, 13)
    _transmit(t, 'iiiib%di' % (4 * (((3 + n) >> 2) + 1)), [t.rng.randrange(4)])
    return [t.rng.randrange(256), n, _bytes12(t)]


def nla_jvs_coin_read(t):
    r = t.rng
    for a in (DIRC, BAE8, BAE9, BAEA):
        t.poke8(a, r.randrange(256))
    n = r.choice((-1, 0, 1, 5, 12, 12, 13))
    _transmit(t, 'iiiib%di>i' % max(8 + n, 8), [r.randrange(1, 4)])
    t.ret = 'r0'
    return [r.randrange(256), r.randrange(256), n, _bytes12(t)]


def nla_jvs_payout_inc(t):
    r = t.rng
    for a in (DIRC, BAE8, BAE9, BAEA):
        t.poke8(a, r.randrange(256))
    _reply(t)
    _transmit(t, 'iiiib8i>i', [r.randrange(4)])
    t.ret = 'r0'
    return []


def nla_jvs_poll(t):
    r = t.rng
    c = _Calls(t)
    if r.random() < 0.7:
        t.poke32(HOOK, c.recorder('i', 0, 2))
    else:
        t.poke32(HOOK, 0)
    _reply(t)
    _transmit(t, 'iiiipi>i', _busy(t))
    t.ret = 'r0'
    return [t.buf(56)]


def nla_jvs_id_read(t):
    r = t.rng
    for a in (DIRC, BAE8, BAE9, BAEA):
        t.poke8(a, r.randrange(256))
    c = _Calls(t)
    if r.random() < 0.7:
        t.poke32(HOOK, c.recorder('', 0, 3))
    else:
        t.poke32(HOOK, 0)
    _reply(t, nul=r.randrange(0, 28) + 4)               # a NUL in the first 28 bytes: the ID string ends there
    _transmit(t, 'iiii-i>i', [r.randrange(1, 8), 0xFFFFFFFF, 0xFFFFFFFF, r.randrange(1, 8)])   # the buffer: a stack address
    return []


def nla_jvs_state_out(t):
    r = t.rng
    t.poke32(STATE_PTR, t.buf(0x108))
    for k in range(56):
        t.poke32(STATE + 4 * k, r.randrange(1 << 32))
    return []


def nla_jvs_state_in(t):
    r = t.rng
    t.poke32(STATE_PTR, t.buf(0x108))
    for k in range(56):
        t.poke32(STATE + 4 * k, r.randrange(1 << 32))
    return []


def nla_thunk_8c0710fc(t):
    _Calls(t).replace(0x8C0710FC, '', 0, 1)
    return []


def nla_board_setup(t):
    c = _Calls(t)
    c.replace(0x8C072854, '', t.rng.choice((0, 1)), 1)
    c.replace(0x8C0710FC, '', 0, 2)
    c.replace(0x8C0711DC, 'p', 0, 3)
    c.replace(0x8C0711EA, 'p', 0, 4)
    return []


def nla_tail_8c070fba(t):
    _Calls(t).replace(0x8C070FBA, 'ii', 0, 1)
    return [t.rng.randrange(1 << 32), t.rng.randrange(1 << 32)]


def nla_tail_8c070f54(t):
    c = _Calls(t)
    c.replace(0x8C070F54, '', 0, 1)
    c.replace(0x8C070D8C, '', 0, 2)
    return []


def nla_tail_8c070b62(t):
    _Calls(t).replace(0x8C070B62, 'ii', 0, 1)
    return [t.rng.randrange(1 << 32), t.rng.randrange(1 << 32)]


def nla_tail_8c070c08(t):
    _Calls(t).replace(0x8C070C08, '', 0, 1)
    return []


def nla_tail_8c070fb6(t):
    _Calls(t).replace(0x8C070FB6, '', 0, 1)
    return []

"""tests for match/src/main.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA

JVS_NODES, JVS_INFO, JVS_INPUT, JVS_ACK = 0x8C13CA8C, 0x8C13CA94, 0x8C13DF68, 0x8C141D68
INPUT_6149 = 0x8C13BAD8
JVS_COINS, JVS_SWITCHES, JVS_SYSTEM = 0x8C14B6A0, 0x8C14B8A0, 0x8C14B8E0
SW_SERVICE, SW_TEST, PADS = 0x8C174D68, 0x8C174D6C, 0x8C174D70

SIGS = {     # for snd_load_driver, the one shallow test here
    'sdMemBlkCreate': 'p>i', 'sdMemBlkSetPrm': 'ppiip>i',
    # Sega's, not named yet: sdLibInit, sdDrvInit, sdMemBlkDestroy; and the game's disc_read
    'FUN_8c05ec34': 'pii>i', 'FUN_8c05df8c': 'p>i', 'FUN_8c05eeac': 'p>i', 'FUN_8c07e8d4': 'pp>p',
}


# --- callees faked in the program itself -------------------------------------------------------------------
# A shallow test's made-up results depend only on how many calls came before, so a routine that branches on
# what a callee gives back always goes the same way. For those, the test stays deep and _fakes() writes, over
# the first instructions of each callee named (in both copies of the program), a jump to a few instructions
# that note the callee and its integer arguments in a list in memory and give back the next of a list of
# values the test chose. The lists are in the arena, so the game's routine and ours must make the same calls
# with the same arguments in the same order, and both see the same results, whichever way those send them.
import matchcheck as _mc

_NAMES = _mc.load_names()


def _addr(name):
    return _NAMES[name] if name in _NAMES else int(name[4:], 16)


def _fakes(t, callees, results, room=0x4000):
    """callees: {name: number of integer arguments}; results: what the calls give back, in turn"""
    while len(t.mem) % 4:
        t.mem.append(0)
    base = ARENA + len(t.mem)
    log_ptr, ret_ptr, code = base, base + 4, base + 8
    words, entry = [], {}
    for k in sorted(set(callees.values())):
        while len(words) % 2:
            words.append(0x0009)
        entry[k] = code + 2 * len(words)
        body = [None, 0x6322, 0x2312]                           # mov.l &log,r2; mov.l @r2,r3; mov.l r1,@r3
        body += [0x1341, 0x1352, 0x1363, 0x1374][:min(k, 4)]    # mov.l r4..r7,@(4..16,r3)
        for i in range(4, k):                                   # the arguments on the stack
            body += [0x50F0 | (i - 4), 0x1300 | (i + 1)]        # mov.l @(n,r15),r0; mov.l r0,@(n,r3)
        body += [0x7300 | 4 * (k + 1), 0x2232,                  # add #n,r3; mov.l r3,@r2
                 None, 0x6322, 0x6036, 0x2232, 0x000B, 0x0009]  # mov.l &ret,r2; mov.l @r2,r3; mov.l @r3+,r0;
        if len(body) % 2:                                       # mov.l r3,@r2; rts; nop
            body.append(0x0009)
        pool = len(words) + len(body)                           # then the two addresses
        for i, w in enumerate(body):
            if w is None:
                which = 0 if i == 0 else 1
                here = code + 2 * (len(words) + i)
                body[i] = 0xD200 | ((code + 2 * pool + 4 * which - ((here & ~3) + 4)) // 4)
        words += body + [log_ptr & 0xFFFF, log_ptr >> 16, ret_ptr & 0xFFFF, ret_ptr >> 16]
    blob = bytearray(8) + b''.join(struct.pack('<H', w) for w in words)
    while len(blob) % 4:
        blob.append(0)
    rets = base + len(blob)
    blob += b''.join(struct.pack('<I', v & 0xFFFFFFFF) for v in results)
    log = base + len(blob)
    blob += bytes(room)
    struct.pack_into('<II', blob, 0, log, rets)
    assert t.bytes(bytes(blob)) == base
    taken = []
    for name, k in callees.items():
        e = _addr(name)
        lit = (e + 8 + 3) & ~3
        taken.append((e, lit + 8))
        for i, w in enumerate((0xD000 | ((lit - ((e & ~3) + 4)) // 4), 0xD100 | ((lit + 4 - (((e + 2) & ~3) + 4)) // 4),
                               0x402B, 0x0009)):                # mov.l fake,r0; mov.l its address,r1; jmp @r0; nop
            t.poke8(e + 2 * i, w & 0xFF)
            t.poke8(e + 2 * i + 1, w >> 8)
        for i, b in enumerate(struct.pack('<II', entry[k], e)):
            t.poke8(lit + i, b)
    taken.sort()
    assert all(a[1] <= b[0] for a, b in zip(taken, taken[1:])), 'two faked callees overlap'


def _results(t, n=600, values=(0, 0, 0, 1, 1, 2, 3)):
    return [t.rng.choice(values) for _ in range(n)]


def main(t):
    # deep, with every callee faked (syMalloc and syFree are difftest's own): the results take main through the
    # disc mounted and not, game_init's 0 and not 0, the frame loop with its ways out (mode_frame, the tray)
    # and game_exit's 0 and not 0. Not run: the five "no memory" ways out (syMalloc never fails here) and the
    # loop going on because main_quit_ok is 0 (main itself sets it to 1)
    for a in range(0x8C14B5A8, 0x8C14B6A0, 4):
        t.poke32(a, t.rng.getrandbits(32))
    _fakes(t, {'FUN_8c071a94': 0, 'sbInitSystem': 0, 'njInitDevice': 0, 'njInitSystem': 3,
               'njCalcVertexBufferSize': 1, 'njInitVertexBufferEx': 1, 'njInitMatrix': 2, 'njInit3D': 2,
               'nuInitTextureBuffer': 2, 'njInitTextureEx': 4, 'FUN_8c073070': 0, 'FUN_8c0744ac': 0, 'jvs_read': 0,
               'gdFsMount': 0, 'njSetBackColor': 3, 'snd_load_driver': 0, 'game_init': 0, 'FUN_8c073732': 0,
               'FUN_8c0716be': 0, 'FUN_8c073884': 0, 'sw_edges_q': 0, 'mode_frame': 0, 'njWaitVBlank': 0,
               'gdFsIsTrayOpen': 0, 'game_exit': 0, 'FUN_8c02b664': 0, 'snd_finish': 0, 'njExitTexture': 0,
               'njExitSystem': 0, 'sbExitSystem': 0}, _results(t, values=(0, 0, 0, 0, 1, 2)))
    return []


def snd_load_driver(t):
    t.shallow = True
    return []


def _jvs(t, node, mask=0xFF):
    """the NAOMI library's record of a JVS board and its last answers to "read switches" and "read coins" """
    players, nbytes, coins = t.u32(0, 4), t.u32(0, 5), t.u32(0, 9)
    info = JVS_INFO + 0xAC * node
    for off, v in ((0x94, players), (0x95, 13), (0x96, nbytes), (0x97, coins)):
        t.poke8(info + off, v)
    sw, coin = t.u32(0, 0x40), t.u32(0x80, 0xC0)
    t.poke32(JVS_ACK + 0x400 * node + 4 * 0x20, sw)
    t.poke32(JVS_ACK + 0x400 * node + 4 * 0x21, coin)
    for a, n in ((sw, 2 + players * nbytes), (coin, 1 + 2 * coins)):
        t.poke8(JVS_INPUT + 0x200 * node + a, t.rng.choice((1, 1, 1, 1, 0, 2)))     # the report: 1 is "normal"
        for i in range(1, n + 4):
            t.poke8(JVS_INPUT + 0x200 * node + a + i, t.rng.getrandbits(8) & mask)


def _junk(t, addr, n):
    for i in range(n):
        t.poke8(addr + i, t.rng.getrandbits(8))


def jvs_read(t):
    nodes = t.rng.choice((0, 1, 1, 2))
    t.poke32(JVS_NODES, nodes)
    _jvs(t, 0)
    _jvs(t, 1)
    _junk(t, JVS_SWITCHES, 0x41)
    _junk(t, JVS_COINS, 0x20)
    return []


def _pads(t):
    pads = [t.buf(0x34), t.buf(0x34)]
    t.poke32(PADS, pads[0])
    t.poke32(PADS + 4, pads[1])
    _junk(t, JVS_SWITCHES, 0x41)


def pad_read(t):
    _pads(t)
    t.ret = 'r0'
    return [t.u32(0, 1) | t.rng.choice((0, 0, 0x100, 0xFFFFFF00))]


def sw_edges_q(t):
    # run whole: jvs_read and pad_read are the game's own in both. Each of the five things that switch the
    # test and service switches on (the board's two push switches, which are 0 when pushed, the JVS board's
    # test bit and the two players' service bits) is off more often than not, so both switches go both ways
    t.poke32(JVS_NODES, t.u32(0, 1))
    mask = t.rng.choice((0xFF, 0x3F, 0x3F, 0x3F))       # 0x3F: no test (0x80) or service (0x40) bit in the answers
    _jvs(t, 0, mask)
    _jvs(t, 1, mask)
    _pads(t)
    for i in range(0x41):           # what jvs_read leaves alone when an answer is not "normal"
        t.poke8(JVS_SWITCHES + i, t.rng.getrandbits(8) & mask)
    t.poke8(INPUT_6149 + 5, t.rng.getrandbits(8) | t.rng.choice((0x10, 0x20, 0x30, 0x30, 0x30, 0x30)))
    _junk(t, SW_SERVICE, 8)
    return []

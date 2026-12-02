"""tests for match/src/mode_sel_draw.c (tools/difftest.py; match/GUIDE.md says how they are written). The work (0x24 bytes) is
made per call from CASES (play_mode, the layout flag, the cursor, the frames and the state, the alphas); the drawing calls
(sprite_draw_pos, credit_msg_draw, sprite_digits_draw) are recorders (_Calls: their arguments, the places they get and the
text, are logged and compared); sprintf and the division run as the game's own."""
import random
import struct

from model import _Calls as _Plain

PLAY_MODE = 0x8C174E4C
COLOURS = (0x8C0DD998, 0x8C0DD99C)           # draw_color_a and draw_color_b
A = dict(sprite_draw_pos=0x8C07C5F0, credit_msg_draw=0x8C080370, sprite_digits_draw=0x8C0D087C)
UNREACHED = {'mode_sel_draw': 'the option loop runs for 2 options, or 3 when the layout flag is set: its count is never 0 or below (8C0D0A2C), '
                             'and an option past the second in the two-option layout (8C0D0B38) or past the third (8C0D0BA6) is never drawn'}
SIGS = {}


class _Calls(_Plain):
    """model.py's recorders; with globs, the words at those addresses (draw_color_a and b, which the drawing calls read) are
    noted first, in a log of their own, and then the plain recorder runs"""

    def __init__(self, t):
        super().__init__(t)
        self.glog = _Plain(t)

    def replace(self, addr, sig='', ret=0, tag=0, mem=(), put=(), globs=()):
        rec = self.recorder(sig, ret, tag, mem, put)
        if globs:
            code = [('lit', 1, self.glog.cell), 0x6012, 0xE200 | tag & 0x7F, 0x2022, 0x7004]
            for g in globs:
                code += [('lit', 3, g), 0x6332, 0x2032, 0x7004]  # mov.l g,r3; mov.l @r3,r3; mov.l r3,@r0; add #4,r0
            code += [0x2102, ('lit', 0, rec), 0x402B, 0x0009]     # mov.l r0,@r1; mov.l rec,r0; jmp @r0; nop
            if len(code) % 2:
                code.append(0x0009)
            lits, out = [], []
            for i, c in enumerate(code):
                if isinstance(c, tuple):
                    at = len(code) * 2 + 4 * len(lits)
                    lits.append(c[2])
                    c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
                out.append(c)
            rec = self.t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))
        jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
        for i, x in enumerate(jump + struct.pack('<I', rec)):
            self.t.poke8(addr + i, x)


def _D(**o):
    return o


def _cases():
    c = []
    for pm in (0, 1, 2, 3):
        for three in (0, 1):
            c.append(_D(pm=pm, three=three))
    for three in (0, 1):
        for cur in (0, 1, 2, -1, 5):
            c.append(_D(three=three, cursor=cur, state=0))
    # the number: the states, the frames at and around each mask's edge, the shade's clamp
    for st in (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xFFFF, 0x10002, 0x10003):
        c.append(_D(state=st & 0xFFFF, frames=60))
    for fr in (0, 1, 59, 60, 61, 118, 119, 120, 121, 179, 180, 239, 240, 241, 300, 359, 360, 361, 362, 419, 420, 480, 481,
               600, 1000, 5999, 61740, 61799):
        for st in (2, 7):
            c.append(_D(state=st, frames=fr))
    for fr in (240, 120, 2, 0x168):
        c.append(_D(state=8, frames=fr))
        c.append(_D(state=3, frames=fr))
        c.append(_D(state=1, frames=fr))
    for q in (0, 1, 2, 3, 4, 5, 6, 9, 10, 99):
        c.append(_D(state=2, frames=q * 60 + 59, three=q & 1))
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def mode_sel_draw(t):
    t.ret = None
    i = _index(t, 'mode_sel_draw')
    o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke8(PLAY_MODE, o.get('pm', rng.choice((0, 1, 2, 3))))
    c = _Calls(t)
    c.replace(A['sprite_draw_pos'], 'iib12i', tag=1, globs=COLOURS)
    c.replace(A['credit_msg_draw'], 'i', tag=2)
    c.replace(A['sprite_digits_draw'], 'ib12p', tag=3, mem=((2, 1, 0, 0),), globs=COLOURS)
    b = bytearray(rng.getrandbits(8) for _ in range(0x24))
    struct.pack_into('<f', b, 0, rng.uniform(100.0, 800.0))
    struct.pack_into('<I', b, 0x0C, o.get('frames', rng.choice((0, 59, 100, 130, 250, 361, 700))))
    struct.pack_into('<H', b, 0x10, o.get('state', rng.choice((0, 1, 2, 3, 4, 7, 8, 9))))
    struct.pack_into('<h', b, 0x16, o.get('cursor', rng.randint(0, 2)))
    struct.pack_into('<B', b, 0x22, o.get('three', rng.randint(0, 1)))
    return [t.bytes(bytes(b))]


mode_sel_draw.calls = len(CASES)

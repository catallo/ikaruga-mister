"""tests for match/src/attract.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
from model import _Calls
from sprite2d import DRAW_CALLS, _record

G_FRAME, G_MODE_PREV, G_MODE, G_ATTRACT = 0x8C174E00, 0x8C174E24, 0x8C174E28, 0x8C174E48
CREDIT_INFO = 0x8C174D80            # NLA_CREDIT_INFO: Player[i] 0x10 a side (Credit, Remain, BaseRate, Status),
                                    # CoinFlag +0x40, ChuteType +0x44
DF4 = 0x8C174DF4                    # Sint8 DAT_8c174df4[2]: -1 once a player has played
E50, E54 = 0x8C174E50, 0x8C174E54   # the players' bits of the pause and the continue
PADS = 0x8C174D70                   # pad1_q: two Pad pointers (Pad: +0x10 pressed)
STAGE = 0x8C1E7D24                  # stage_state_q: over[2] +0x24, playing +0x27, no_join +0x28, no_pause +0x29
CREDIT_MSG = 0x8C1E7D08
NLA_CHANGE_SEQ, NLA_GET_DATA, NLA_GET_SOUND, NLA_CHECK_ENOUGH = 0x8C073384, 0x8C073244, 0x8C073358, 0x8C073394
SND_STOP_ALL, SND_MIDI_START = 0x8C07E450, 0x8C07DC00


def _df4(t):
    for i in range(2):
        t.poke8(DF4 + i, t.rng.choice((0xFF, 0, 1)))


def _credit_info(t):
    """the coin-op's credits, a side at a time: the coins, the credits and the status (0 insert coin, 1 insert
    more, 2 press start, and 3, which the messages do not know)"""
    r = t.rng
    for i in range(2):
        base = CREDIT_INFO + 0x10 * i
        t.poke32(base, r.choice((0, 1, 2, 12, r.randrange(256))))
        t.poke32(base + 4, r.choice((0, 1, 2)))
        t.poke32(base + 8, r.choice((0, 1, 2, 3)))
        t.poke32(base + 0xC, r.choice((0, 1, 2, 2, 3)))
    t.poke32(CREDIT_INFO + 0x40, r.choice((0,) * 8 + (1,)))        # CoinFlag: free play
    t.poke32(CREDIT_INFO + 0x44, r.choice((0, 1)))              # ChuteType: one slot, or one each side


def credit_frame(t):
    """the library's calls and the coin's sound are recorders (their results chosen by the test); credit_info is
    the test's own"""
    r = t.rng
    _df4(t)
    _credit_info(t)
    t.poke8(G_ATTRACT, r.choice((0, 1, 1)))
    t.poke8(G_MODE_PREV, r.choice((0, 2, 3, 11)))
    t.poke8(G_MODE, r.choice((0, 0, 5)))
    c = _Calls(t)
    c.replace(NLA_CHANGE_SEQ, 'ii', 0, 1)
    c.replace(NLA_GET_DATA, 'p', 0, 2)
    c.replace(NLA_GET_SOUND, '', r.choice((0, 1, 2, 3)), 3)
    c.replace(SND_STOP_ALL, '', 0, 4)
    c.replace(SND_MIDI_START, 'ii', 0, 5)
    t.ret = 'r0'
    return []


def credit_enough(t):
    _df4(t)
    c = _Calls(t)
    c.replace(NLA_CHECK_ENOUGH, 'ii', t.rng.choice((0, 1, 2)), 1)
    t.ret = 'r0'
    return [t.rng.choice((0, 1))]


def credit_draw(t):
    """the credit lines, through sprintf and text_draw (the drawing replaced by the recorders)"""
    _credit_info(t)
    _record(t, DRAW_CALLS)
    return []


# credit_msg_draw's cases, one for each of the 25 calls in turn (the test's counter): each takes one way through
# the routine, the rest of its inputs random. (p, what to set; defaults: no gate blocks, status random)
_CASES = [
    (0, dict(playing=1)), (1, dict(no_join=2)), (0, dict(no_pause=1)), (1, dict(g_mode=1)),
    (0, dict(frame=40)), (0, dict(over0=4)), (1, dict(over1=4)), (0, dict(no_join=0x80)),
    (1, dict(E54=2)), (0, dict(E50=1)),
    (0, dict(st=(0, 0))), (1, dict(st=(0, 0))), (0, dict(st=(1, 1))), (1, dict(st=(1, 1))),
    (0, dict(st=(2, 2))), (1, dict(st=(2, 2))), (0, dict(st=(3, 3))),
    (2, dict(attract=0, prev=11, chute=0)), (2, dict(chute=0, st=(0, 0))), (2, dict(chute=0, st=(1, 0))),
    (2, dict(chute=0, st=(2, 0))), (2, dict(chute=0, st=(3, 0))), (2, dict(chute=1, st=(0, 1))),
    (2, dict(chute=1, st=(2, 3))), (2, dict(chute=1, st=(3, 2))),
]
_calls = [0]


def credit_msg_draw(t):
    """the message on a side (0, 1) or in the middle (2): the stage's flags, the coins, each player's status"""
    r = t.rng
    p, o = _CASES[_calls[0] % len(_CASES)]
    _calls[0] += 1
    bit = 1 << p
    st = o.get('st', (r.choice((0, 1, 2, 3)), r.choice((0, 1, 2, 3))))
    _credit_info(t)
    t.poke32(CREDIT_INFO + 0xC, st[0])
    t.poke32(CREDIT_INFO + 0x1C, st[1])
    t.poke32(CREDIT_INFO + 0x44, o.get('chute', r.choice((0, 1))))      # ChuteType
    _record(t, DRAW_CALLS)
    t.poke8(STAGE + 0x27, o.get('playing', 0) or 0)                    # playing: this side is being played
    t.poke8(STAGE + 0x28, o.get('no_join', 0))                          # no_join: this side, or another
    t.poke8(STAGE + 0x29, o.get('no_pause', 0))
    t.poke8(STAGE + 0x24, o.get('over0', 0))                            # over[0], over[1]: GAME OVER
    t.poke8(STAGE + 0x25, o.get('over1', 0))
    t.poke8(G_MODE, o.get('g_mode', 0))
    t.poke8(G_ATTRACT, o.get('attract', 1))
    t.poke8(G_MODE_PREV, o.get('prev', 0))
    t.poke32(G_FRAME, (r.getrandbits(26) << 6) | o.get('frame', r.randrange(32)))
    t.poke8(E50, o.get('E50', 0))
    t.poke8(E54, o.get('E54', 0))
    t.poke32(CREDIT_MSG, t.words([0]))
    return [p]


def _pad(t):
    """a Pad: 13 words, the 'pressed' one (+0x10) the test's"""
    r = t.rng
    pressed = r.choice((0, 0, 0x08, 0x08, 0x08, 0x04, 0x02, 0x01, 0x0C, 0x09, 0x10))
    return t.words([r.getrandbits(32) for _ in range(4)] + [pressed] + [r.getrandbits(32) for _ in range(8)])


def attract_input_q(t):
    r = t.rng
    c = _Calls(t)
    c.replace(SND_STOP_ALL, '', 0, 1)
    _credit_info(t)
    t.poke32(PADS, _pad(t))
    t.poke32(PADS + 4, _pad(t))
    t.poke8(G_ATTRACT, r.choice((0, 1, 1, 1)))
    t.poke8(G_MODE, r.choice((0,) * 8 + (1,)))
    t.poke8(G_MODE_PREV, r.choice((0, 2, 4, 4, 3, 11)))
    t.ret = 'r0'
    return []

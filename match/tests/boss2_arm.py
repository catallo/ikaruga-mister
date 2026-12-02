"""tests for match/src/boss2_arm.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

TASK_CREATE, TASK_END, SND_MIDI_PLAY = 0x8C079314, 0x8C079474, 0x8C07DD44
HIT_LIST_ADD, OBJ_MODEL_DRAW, OBJ_INIT, NODES_CLOSE = 0x8C08A5E4, 0x8C0900F4, 0x8C08A394, 0x8C07ACD8
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'snd_midi_play': 'pi>i', 'hit_list_add': 'ip',
        'obj_model_draw': 'iip>i', 'obj_init': 'pchhpp', 'model_nodes_close': 'p', 'njPushMatrixEx': '',
        'njPopMatrixEx': '', 'njSetMatrix': 'ip', 'njTranslate': 'ifff', 'njRotateX': 'ii', 'njRotateY': 'ii'}

_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case is run at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, b):
    """a task's work (its 0x18-byte header before it): the bytes b"""
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return hdr + 0x18


def _boss(t, timer_on=0, closing=0, hurt=0, hit=(0, 0)):
    """the second boss's work (0x7A8 bytes): its flags, its five node trees and its matrix; junk elsewhere"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7A8))
    b[0], b[1] = hit
    b[0xE] = closing
    b[0xF] = hurt
    b[0x114] = timer_on
    struct.pack_into('<5I', b, 0x354, *[t.rng.randint(0x10000, 0xFFFFFFF) & ~3 for _ in range(5)])
    struct.pack_into('<16f', b, 0x368, *[t.rng.uniform(-2, 2) for _ in range(16)])
    return _work(t, b)


def _arm(t, boss, state, side, drawn=0, bounced=0, height=0.0, vel=0.0, hflag=0, hteam=0x35, rot=None):
    """a side piece's work (0x68 bytes): its state, side, place, hit object and angles"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x68))
    struct.pack_into('<I', b, 0, boss)
    b[4], b[5], b[6], b[7] = drawn, bounced, state, side
    struct.pack_into('<I', b, 8, 0x40002 + side)
    struct.pack_into('<4f', b, 0xC, -6.15 if side == 0 else 6.15, 1.5, 12.96, height)
    struct.pack_into('<H', b, 0x1C, t.rng.choice((0, 0x80, 0x100, 2)))
    b[0x1E], b[0x1F] = hteam, hflag
    if rot is None:
        rot = (t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<2i', b, 0x5C, *rot)
    struct.pack_into('<f', b, 0x64, vel)
    return _work(t, b)


# (state, side, timer_on, closing, hurt, the boss's hit byte for the side, height, vel, bounced, hit flag, team,
#  drawn): the 25 calls go through these in turn
CASES = [
    (0, 0, 0, 0, 0, 0, 5.0, 0.0, 0, 0, 0x35, 0),         # waits: the boss's timer is off
    (0, 1, 1, 0, 2, 0, 5.0, 0.0, 0, 0, 0x36, 0),         # starts the fall
    (1, 0, 0, 0, 0, 0, 0.1, -0.5, 0, 0, 0x35, 0),        # lands hard: bounces, with the sound (left)
    (1, 1, 0, 0, 1, 0, 0.1, -0.5, 0, 0, 0x36, 0),        # lands hard: bounces, no sound (right)
    (1, 0, 0, 0, 3, 0, 0.01, -0.02, 0, 0, 0x35, 0),      # comes to rest: state 2
    (1, 1, 0, 0, 4, 0, 3.0, -0.1, 0, 0, 0x36, 0),        # still in the air
    (2, 0, 1, 0, 1, 1, 10.0, 0.0, 0, 0, 0x35, 0),        # hit on the left: state 3
    (2, 1, 1, 0, 2, 1, 1.0, 0.0, 0, 0, 0x36, 0),         # hit on the right, low
    (2, 0, 1, 1, 3, 0, 5.0, 0.0, 0, 0, 0x35, 0),         # the boss closing: sinks by the hurt factor
    (2, 0, 1, 0, 0, 0, 5.0, 0.0, 1, 0, 0x35, 0),         # the raise is cleared
    (2, 0, 1, 0, 4, 0, 10.0, 0.0, 0, 1, 0x35, 0),        # hit object's flag matches its team: raised
    (2, 0, 1, 0, 2, 0, 19.0, 0.0, 0, 1, 0x35, 0),        # raised past 19.5: held at 19.5
    (2, 1, 1, 0, 0, 0, 1.5, 0.0, 0, 0, 0x36, 0),        # not matched, low: the boss's flag 0
    (2, 0, 1, 0, 0, 0, 0.0, 0.0, 0, 0, 0x35, 0),        # on the ground: nothing to sink
    (3, 0, 0, 0, 0, 0, 4.0, 0.2, 0, 0, 0x35, 1),        # drawn: the task ends
    (3, 1, 0, 0, 0, 0, 4.0, 0.2, 0, 0, 0x36, 0),        # not drawn: falls and spins
    (3, 0, 0, 0, 4, 0, -1.0, -0.3, 0, 0, 0x35, 0),      # falls with the hurt 4
    (4, 0, 0, 0, 0, 0, 1.0, 0.0, 0, 0, 0x35, 0),        # no state: nothing
    (1, 0, 0, 0, 2, 0, 0.1, -0.5, 0, 0, 0x35, 0),       # bounce again on the left
    (2, 1, 1, 0, 3, 0, 6.0, 0.0, 0, 1, 0x36, 0),        # right, matched, raised
    (2, 0, 1, 0, 4, 0, 1.0, 0.0, 1, 0, 0x35, 0),        # right after a raise
    (1, 1, 0, 0, 0, 0, 0.0, -0.001, 0, 0, 0x36, 0),     # on the ground: rests
    (3, 1, 0, 0, 2, 0, 2.0, -0.005, 0, 0, 0x36, 0),     # falls and spins (not drawn)
    (2, 0, 1, 1, 0, 0, 0.0, 0.0, 0, 0, 0x35, 1),       # the boss closing on the ground
    (0, 0, 1, 4, 0, 0, 0.0, 0.0, 0, 0, 0x35, 0),       # a timer, the hurt factor not used yet
]


def boss2_arm_update(t):
    t.ret = None
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(SND_MIDI_PLAY, 'pi>i')
    k = _next() - 1
    st, side, timer_on, closing, hurt, bhit, height, vel, bounced, hflag, team, drawn = CASES[k]
    boss = _boss(t, timer_on=timer_on, closing=closing, hurt=hurt, hit=(bhit, 0) if side == 0 else (0, bhit))
    a = _arm(t, boss, st, side, drawn=drawn, bounced=bounced, height=height, vel=vel, hflag=hflag, hteam=team)
    return [a]


def boss2_arm_draw(t):
    t.ret = None
    t.shallow = True                # the matrix calls and the hit and model draws are noted, not run
    k = _next() - 1
    boss = _boss(t)
    a = _arm(t, boss, t.rng.choice((0, 1, 2, 3)), t.rng.choice((0, 1)),
             height=t.rng.uniform(-5, 25), vel=t.rng.uniform(-1, 1))
    return [a]


def boss2_arm_create(t):
    t.ret = None
    k = _next() - 1
    side = k % 2
    boss = _boss(t, timer_on=t.rng.choice((0, 1)), hurt=t.rng.randint(0, 4))
    c = _Calls(t)
    arm = t.buf(0x68)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    c.replace(OBJ_INIT, 'pchhpp')
    return [boss, side]


def boss2_free(t):
    t.ret = None
    c = _Calls(t)
    c.replace(NODES_CLOSE, 'p')
    boss = _boss(t)
    return [boss]

"""tests for match/src/boss_arm.c (tools/difftest.py; match/GUIDE.md says how they are written). The boss is a 0x6C4-byte
buffer with its flag (+0x3F0) and angle (+0x3EC) poked; the circle's centre and the arms' probe place (8C200DFC and
8C200E08 lie outside the program image) are poked. The arms' task's work holds the boss. Its area and hit-list calls, the
task end, the models, the matrix stack's push and pop and the obj_make are recorders noting their arguments; njSin, njCos
and njRotateX run as the game's own."""
import struct

from model import _Calls

_CALLS = [0]

CENTRE = 0x8C200DFC             # DAT_8c200dfc: the circle's centre (x, y), outside the program image: poked
PLACE = 0x8C200E08              # DAT_8c200e08: the place the arms' area is probed at: poked

SIGS = {'area_add': 'pp', 'area_rotate': 'ppi', 'task_end': 'p', 'task_create': 'ppii>p', 'obj_make': 'ppchhpp',
        'model_draw': 'ii', 'hit_list_add': 'ip', 'njPushMatrixEx': '', 'njPopMatrixEx': ''}


def _a(name):
    from main import _addr
    return _addr(name)


def _next():
    """which of the 25 calls this is: 1 to 25"""
    _CALLS[0] += 1
    return _CALLS[0] % 25 + 1


def _boss(t, flag, angle):
    """the boss's work: 0x6C4 bytes of junk with its flag at +0x3F0 and its angle at +0x3EC"""
    boss = t.buf(0x6C4)
    t.poke8(boss + 0x3F0, flag)
    t.poke32(boss + 0x3EC, angle & 0xFFFFFFFF)
    return boss


def _poke_circle(t):
    t.pokef(CENTRE, t.rng.uniform(-100, 100))
    t.pokef(CENTRE + 4, t.rng.uniform(-100, 100))
    for k in range(3):
        t.pokef(PLACE + 4 * k, t.rng.uniform(-100, 100))


def boss_arms_update(t):
    """the boss's flag clear (the task ends) or set (the three arms placed); the angle anywhere in the turn"""
    c = _Calls(t)
    n = _next()
    c.replace(_a('area_add'), 'pp', tag=1, mem=[(0, 3, 0, 4)])
    c.replace(_a('area_rotate'), 'ppi', tag=2, mem=[(1, 16, 0, 4)])
    c.replace(_a('task_end'), 'p', tag=3)
    _poke_circle(t)
    boss = _boss(t, 0 if n % 4 == 0 else 1, t.rng.randrange(0x10000))
    return [t.words([boss])]


def boss_arms_make(t):
    """task_create gives the work (its 4 bytes) or 0 on alternate calls"""
    c = _Calls(t)
    n = _next()
    c.replace(_a('task_create'), 'ppii>p', ret=t.buf(4) if n % 2 else 0)
    return [t.buf(0x6C4)]


def boss_arm_make(t):
    """the arm's four pieces: their teams by their index, their parts from the tables"""
    c = _Calls(t)
    c.replace(_a('obj_make'), 'ppchhpp')
    arm = t.buf(0x118)
    return [t.buf(0x6C4), arm]


def boss_arm_draw(t):
    """the arm with 0 to 4 pieces gone, the boss alive or not (its pieces are hit-listed only while it lives)"""
    c = _Calls(t)
    n = _next()
    c.replace(_a('model_draw'), 'ii')
    c.replace(_a('hit_list_add'), 'ip')
    c.replace(_a('njPushMatrixEx'), '')
    c.replace(_a('njPopMatrixEx'), '')
    boss = _boss(t, n & 1, 0)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x118))
    b[0] = (n >> 1) % 5
    struct.pack_into('<4i', b, 8, *[t.rng.randrange(0x10000) for _ in range(4)])
    return [boss, t.bytes(bytes(b))]

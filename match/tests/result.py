"""tests for match/src/result.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

STAGE, SHIPS, PADS, DIRQ = 0x8C1E7D24, 0x8C1E7E88, 0x8C174D70, 0x8C1E7E84
E4C, E50, G_MODE_PREV = 0x8C174E4C, 0x8C174E50, 0x8C174E24
BONUS, KEEP, TIME_LEFT, COLOR_A = 0x8C1FFDDC, 0x8C200DEC, 0x8C200DE8, 0x8C0DD998

UNREACHED = {
    'result_step': "the switch's compare against 0 (8C08F0E6): the state byte is read unsigned, never below 0",
    'clear_bonus_update': "the switch's compare against 0 (8C08F7A0): the state byte is read unsigned, never below 0",
}

SIGS = {
    'task_end': 'p', 'task_create': 'ppii>p', 'text_draw': 'ippi', 'sprite_draw_pos': 'iipi>i',
    'side_pos': 'ipff', 'njCos': 'i>f',
}

# the callees replaced by recorders (the sound, the fades, the score and the banners are the hardware's or the
# stage's business); the log is compared, with its arguments
CALLS = {
    'banner_create': (0x8C08EF2C, 'fffpp'), 'snd_midi_vol': (0x8C07DE7C, 'iii'), 'snd_midi_play': (0x8C07DD44, 'pi'),
    'snd_shot_play': (0x8C07E1B0, 'pi'), 'fade_set': (0x8C07A3FC, 'iiii'), 'score_add': (0x8C082514, 'ii'),
    'score_record_stage': (0x8C085250, 'i'), 'snd_stop_all': (0x8C07E450, ''),
}


def _rec(t, skip=()):
    c = _Calls(t)
    for tag, (name, (addr, sig)) in enumerate(sorted(CALLS.items()), 1):
        if name not in skip:
            c.replace(addr, sig, 0, tag)
    return c


def _work(t, body):
    """a task's work (the 0x18-byte header before it), made from body; returns its address"""
    return t.bytes(bytes(0x18) + bytes(body)) + 0x18


def _ships(t):
    for i in range(2):
        a = t.buf(0x6C)
        t.mem[a - ARENA + 0xD] = t.rng.choice((0, 0, 1, 3))
        t.mem[a - ARENA] = t.rng.getrandbits(8)
        t.poke32(SHIPS + 4 * i, a)
    for i in range(4):
        t.poke8(DIRQ + i, t.rng.getrandbits(8))
    t.poke8(STAGE + 0x5C, t.rng.getrandbits(8))
    t.poke8(STAGE + 0x5D, t.rng.getrandbits(8))


def _ranks(t):
    """the limits of a stage's ranks: 11 falling values then 0"""
    v = sorted((t.rng.randrange(1, 100_000_000) for _ in range(11)), reverse=True)
    return t.words(v + [0])


def _result(t, **kw):
    """a result's work (0x4C bytes) with what is given and the rest random"""
    r = t.rng
    b = bytearray(r.getrandbits(8) for _ in range(0x4C))
    b[0] = kw.get('state', r.randrange(0, 17))
    b[1] = kw.get('rank', r.randrange(0, 14))
    b[2] = kw.get('alpha', r.choice((0, 5, 250, 255, r.getrandbits(8))))
    b[3] = kw.get('level', r.choice((0, 2, 3, 4, 100, 255, r.getrandbits(8))))
    b[4] = kw.get('fading', r.randrange(0, 2))
    b[5] = kw.get('target', r.choice((100, 255, r.getrandbits(8))))
    b[6] = kw.get('players', r.randrange(0, 4))
    struct.pack_into('<H', b, 8, kw.get('timer', r.randrange(0, 200)))
    for off in (0xA, 0x1A, 0x2A):
        txt = (b'%d' % r.randrange(0, 10**6)) + b'\0'
        b[off:off + len(txt)] = txt
    struct.pack_into('<3f', b, 0x3C, 288.0, 96.0, 1.0019)
    struct.pack_into('<I', b, 0x48, _ranks(t))
    return _work(t, b)


def _stage_scores(t, p):
    """the stage's records of the two players (score and chain at +0x50 + 8 * the scene, +0x80 + 8 * the scene)"""
    r = t.rng
    for a in range(0x50, 0xF0, 8):
        t.poke32(STAGE + a, r.randrange(0, 90_000_000))
        t.poke32(STAGE + a + 4, r.randrange(0, 100) << 16 | r.randrange(0, 100))
    t.poke8(STAGE + 0x18, p.get('ss18', r.randrange(0, 2)))


def bonus_keep_set(t):
    return [t.u32(0, 255)]


def bonus_reset(t):
    t.poke32(BONUS, t.rng.getrandbits(32))
    return []


def bonus_add(t):
    t.poke32(BONUS, t.rng.getrandbits(32))
    return [t.rng.choice((1, 2, 0xFFFF, 0xFFFE, t.u32(0, 0xFFFF)))]


def banner_draw(t):
    t.shallow = True
    t.ret = None
    owner = _result(t)
    t.poke32(COLOR_A, t.rng.getrandbits(32))
    return [_work(t, struct.pack('<2I5fI', 0, owner, 0, 0, 0, 0, 0, t.rng.getrandbits(32)) + bytes(4))]


def banner_update(t):
    t.shallow = True
    t.ret = None
    owner = _work(t, bytes(0x4C))
    t.mem[owner - ARENA - 0x17] = t.rng.choice((0, 0, 1, 2))
    t.mem[owner - ARENA + 2] = t.rng.choice((0, 0, 7, 255))
    return [_work(t, struct.pack('<2I', 0, owner) + bytes(0x18))]


def banner_create(t):
    t.shallow = True
    t.ret = None
    return [t.f(-100.0, 400.0), t.f(-100.0, 400.0), t.f(0.5, 3.0), _result(t), t.words([0x41424300])]


def result_rank_pick(t):
    _ships(t)
    t.poke8(E4C, t.rng.choice((0, 1, 2, 3, 3, 1, 2)))
    t.ret = None
    w = _result(t)
    limits = sorted((t.rng.randrange(1, 100_000_000) for _ in range(t.u32(1, 12))), reverse=True) + [0]
    t.mem[w - ARENA + 0x48:w - ARENA + 0x4C] = struct.pack('<I', t.words(limits))
    return [w, t.rng.choice((0, 1, limits[0] + 1, limits[-2], t.rng.randrange(0, 100_000_000), limits[len(limits) // 2]))]


def result_draw(t):
    t.shallow = True
    t.ret = None
    t.poke32(COLOR_A, t.rng.getrandbits(32))
    return [_result(t, state=t.rng.choice((0, 3, 14, 14, 15, 15, 15, 16, 200, t.rng.randrange(0, 255))))]


# the 25 calls of result_step, one case each (state, and what it needs): see the test's text
_STEP = [
    dict(state=0, prev=9), dict(state=0, prev=10), dict(state=1, timer=89), dict(state=1, timer=90),
    dict(state=2), dict(state=3, timer=44), dict(state=16, timer=45), dict(state=17),
    dict(state=4, players=3), dict(state=4, players=1), dict(state=4, players=2),
    dict(state=5, timer=44), dict(state=5, timer=45, ss18=1, players=3), dict(state=5, timer=45, ss18=0, players=1),
    dict(state=5, timer=45, ss18=0, players=2), dict(state=6), dict(state=8), dict(state=10), dict(state=12),
    dict(state=13), dict(state=14, timer=100), dict(state=14, timer=151, prev=10, level=100, alpha=50),
    dict(state=14, timer=151, prev=10, level=2, alpha=0), dict(state=14, timer=151, prev=9, alpha=100),
    dict(state=14, timer=151, prev=9, alpha=0),
]
_n = [0]


def result_step(t):
    k = _STEP[_n[0] % len(_STEP)]
    _n[0] += 1
    r = t.rng
    _rec(t)
    _ships(t)
    _stage_scores(t, k)
    t.poke8(E4C, r.choice((1, 2, 3, 3)))
    t.poke32(BONUS, r.randrange(0, 100))
    t.poke8(G_MODE_PREV, k.get('prev', r.choice((6, 7, 8, 9, 10))))
    t.ret = 'r0'
    kw = {x: y for x, y in k.items() if x in ('state', 'timer', 'players', 'level', 'alpha')}
    if k['state'] == 5:
        kw['alpha'] = r.choice((0, 255, 100))
    return [_result(t, **kw)]


def result_update(t):
    r = t.rng
    k = r.choice(_STEP[-6:] + _STEP[-3:])
    _rec(t)
    _ships(t)
    _stage_scores(t, k)
    prev = r.choice((6, 9, 10))
    t.poke8(G_MODE_PREV, prev)
    t.poke8(E4C, r.choice((1, 2, 3)))
    t.poke8(E50, r.getrandbits(8))
    for i in range(2):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 8, r.choice((0, 1, 2, 4, 6, 7, 8)))
        t.poke32(PADS + 4 * i, a)
    return [_result(t, state=14, timer=r.choice((100, 151, 151, 151)), alpha=r.choice((0, 0, 10, 255)),
                    level=r.choice((2, 100)))]


def result_create(t):
    r = t.rng
    _rec(t)
    _ships(t)
    t.poke8(STAGE + 0x29, r.choice((0, 0, 0, 1)))
    t.poke8(STAGE + 0x2C, r.getrandbits(8))
    t.poke8(E4C, r.choice((1, 2, 3)))
    t.poke8(E50, r.getrandbits(8))
    t.poke8(G_MODE_PREV, r.choice((6, 9, 10)))
    t.poke8(KEEP, r.choice((0, 1)))
    t.poke32(BONUS, r.randrange(0, 100))
    return [_ranks(t)]


def clear_bonus_update(t):
    r = t.rng
    _rec(t)
    _ships(t)
    t.poke8(E4C, r.choice((1, 2, 3, 3)))
    t.poke8(STAGE + 2, r.getrandbits(8))
    t.poke8(STAGE + 3, r.getrandbits(8))
    for a in (0x68, 0x6C, 0x78, 0xA8):
        t.poke32(STAGE + a, r.getrandbits(32))
    state = r.choice((0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 5, 6, 200))
    timer = {1: r.choice((89, 90)), 3: r.choice((44, 45)), 5: r.choice((100, 151, 151))}.get(state, r.randrange(0, 100))
    return [_result(t, state=state, timer=timer, alpha=r.choice((0, 0, 3, 255, 100)))]


def clear_bonus_create(t):
    r = t.rng
    _rec(t)
    _ships(t)
    t.poke8(STAGE + 0x29, r.choice((0, 0, 0, 1)))
    t.poke8(STAGE + 0x2C, r.getrandbits(8))
    t.poke8(E50, r.getrandbits(8))
    return []


def boss_timer_draw(t):
    t.shallow = True
    t.ret = None
    t.poke8(STAGE + 0x28, t.rng.choice((0, 0, 1, 2, 3)))
    b = bytearray(0x34)
    struct.pack_into('<H', b, 0xE, t.rng.choice((0, 5, 23, 24, 31, 32, 0x57, t.rng.getrandbits(16))))
    struct.pack_into('<6f', b, 0x14, *(t.rng.uniform(0, 400) for _ in range(6)))
    b[0x30:0x34] = b'12\0\0'
    return [_work(t, b)]


_TSTATE = (1, 0, 1, 2, 1, 1, 0, 1, 3, 2, 1, 1, 0, 1, 2)
_tn = [0]


def boss_timer_update(t):
    r = t.rng
    t.ret = None
    t.poke32(TIME_LEFT, r.getrandbits(32))
    owner = _work(t, bytes(0x40))
    t.mem[owner - ARENA - 0x17] = r.choice((0, 0, 0, 1))
    start = t.bytes(bytes([r.choice((0, 1, 2))]))
    end = t.bytes(bytes([r.choice((0, 0, 0, 0, 1))]))
    b = bytearray(0x34)
    struct.pack_into('<3I', b, 0, owner, start, end)
    b[0xC] = _TSTATE[_tn[0] % len(_TSTATE)]
    _tn[0] += 1
    struct.pack_into('<HHH', b, 0xE, r.choice((0, 100, 254, 255, 256, r.getrandbits(16))),
                     r.choice((0, 1, 5, 99, 999, 7, 3)), r.choice((1, 1, 1, 2, 60)))
    struct.pack_into('<i', b, 0x2C, r.choice((0, 0x100, 0x3E80, 0x3E7F, 0x4000, 0x3FFF, 0x1000)))
    struct.pack_into('<4s', b, 0x30, b'7\0\0\0')
    return [_work(t, b)]


def boss_timer_create(t):
    r = t.rng
    t.poke32(TIME_LEFT, r.getrandbits(32))
    return [_work(t, bytes(0x40)), t.bytes(bytes(2)), t.bytes(bytes(2)), r.choice((0, 1, 30, 99, 999, 0xFFFF, r.getrandbits(16)))]

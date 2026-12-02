"""tests for match/src/s1_intro.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct
import sys

from model import _Calls

UPDATE = 0x8C09EF80                 # the director's update: its tasks in the snapshots
SND_PLAY, SND_WAIT, SND_SPEED = 0x8C07DD44, 0x8C07DF58, 0x8C07DE00
PLAYERS, ATTRACT, FRAME_RUN = 0x8C174E4C, 0x8C174E3C, 0x8C174E04
CAMERA = 0x8C1E7E90                 # the camera's work (a pointer); its byte +1 is on while the camera moves
SHIPS = 0x8C1E7E88
RAND_SEED = 0x8C174E90
NJ_PUSH, NJ_POP, NJ_SET_MATRIX, CALC_POINT_ROT = 0x8C05A460, 0x8C05A2DC, 0x8C05AC4C, 0x8C079694

SIGS = {
    'sprite_draw_pos': 'iipi>i', 'sprite_draw_3d': 'iipi>i', 'njTranslateEx': 'b12', 'njRotateX': 'pi',
}

# (player 1's place, player 2's, the roll's angle) of the calls whose ships are chosen: the angle limits 0x2000,
# 0x4000 and 0x6000 are met from both sides, with and without each player (the state-1 calls need both)
SHIPS_BY_CALL = {0: (0xFF, 0, 0x3F3F), 2: (0xFF, 1, 0x3F40), 4: (0, 0xFF, 0x3F3F), 5: (1, 0, 0x3F40), 6: (0, 0, 0x1F40),
                 7: (0, 1, 0x1F41), 8: (0, 1, 0x5F3F), 10: (1, 1, 0x5F40), 15: (0xFF, 0xFF, 0x5F3F),
                 12: (0, 0xFF, 0x2000), 9: (0x7F, 0x7F, None), 16: (0x7F, 0x7F, None), 20: (0x7F, 0x7F, None), 13: (0, 0, None), 23: (0xFF, 1, None), 3: (0, 1, None)}

UNREACHED = {}


def _call():
    """which of the 25 calls this is (difftest's seed): the director's test takes up its cases in turn"""
    for m in ('__main__', 'difftest'):
        seed = getattr(sys.modules.get(m), 'SEED', None)
        if seed:
            return seed[0]
    return 0


def _work(t, size, fields=None):
    """a task's work of size bytes (junk), the 0x18-byte header before it; fields: {offset: (format, value)}"""
    body = bytearray(t.rng.randrange(256) for _ in range(size))
    for off, (fmt, v) in (fields or {}).items():
        struct.pack_into(fmt, body, off, v)
    return t.bytes(bytes(0x18) + bytes(body)) + 0x18


def intro_banner_draw(t):
    t.shallow = True
    t.ret = None
    return [_work(t, 0x10)]


def intro_banner_update(t):
    t.ret = None
    rng = t.rng
    state = rng.choice((0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 200))
    alpha = rng.choice((0, 15, 240, 254, 255, 255, 200, 14, 16, rng.getrandbits(8)))
    if state == 2:
        alpha = rng.choice((15, 15, 30, 14, 255, alpha))
    count = rng.choice((0, 179, 180, 181, 182, 0xFFFF, rng.randint(0, 300)))
    return [_work(t, 0x10, {0xC: ('<H', count), 0xE: ('<B', state), 0xF: ('<B', alpha)})]


def _sound(t, port=0):
    c = _Calls(t)
    c.replace(SND_PLAY, 'pi', port, 1)
    c.replace(SND_WAIT, 'ii', port, 2)
    c.replace(SND_SPEED, 'iii', 0, 3)
    return c


def intro_banner_create(t):
    t.ret = None
    _sound(t)
    return []


def intro_star_draw(t):
    t.shallow = True
    t.ret = None
    return [_work(t, 0x14)]


def intro_star_update(t):
    t.ret = None
    rng = t.rng
    z = rng.choice((0.5, 5.0, 6.0, -1.0, rng.uniform(-10, 100)))
    speed = rng.choice((-6.25, -1.25, -0.5, -5.0, rng.uniform(-6.25, -1.25)))
    if rng.random() < 0.3:
        z, speed = rng.choice(((5.0, -5.0), (1.25, -1.25), (2.5, -2.5)))      # z reaches exactly 0
    return [_work(t, 0x14, {0xC: ('<f', z), 0x10: ('<f', speed)})]


def intro_star_create(t):
    t.ret = None
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    return [t.u32(0, 255), t.f(-50, 400), t.f(10, 60)]


def intro_begin(t):
    t.ret = None
    snap = t.snapshot('stage1_a')
    t.poke8(PLAYERS, t.u32(0, 3))
    t.poke8(snap.r32(CAMERA) + 1, t.u32(0, 255))
    for k in (0, 4):
        ship = snap.r32(SHIPS + k)
        t.poke8(ship + 1, t.u32(0, 255))
    return []


def intro_update(t):
    t.ret = None
    rng = t.rng
    snap = t.snapshot('stage1_a')
    w = snap.tasks(UPDATE)[0]
    t.poke32(RAND_SEED, rng.getrandbits(32))
    c = _sound(t, rng.randint(0, 3))
    c.replace(NJ_PUSH, '', 0, 4)
    c.replace(NJ_POP, '', 0, 5)
    c.replace(NJ_SET_MATRIX, 'ip', 0, 6)
    # the matrix routines are recorders; the turned point (a quarter turn of the glow's place) is given back
    c.replace(CALC_POINT_ROT, '--', 0, 7, mem=((0, 3, 0, 4),),
              put=((1, [struct.unpack('<I', struct.pack('<f', rng.uniform(-50, 50)))[0] for _ in range(3)]),))
    cam = snap.r32(CAMERA)
    ships = [snap.r32(SHIPS), snap.r32(SHIPS + 4)]

    def p8(off, v):
        t.poke8(w + off, v)

    def p16(off, v):
        t.poke8(w + off, v & 255)
        t.poke8(w + off + 1, v >> 8 & 255)

    def pf(off, v):
        t.pokef(w + off, v)

    t.poke8(PLAYERS, rng.choice((0, 1, 2, 3, 3, 1, 2)))
    t.poke8(ATTRACT, rng.choice((0, 0, 1)))
    t.poke32(FRAME_RUN, rng.randint(0, 100))
    t.poke8(cam + 1, rng.choice((0, 1)))
    # what this call is about: the frame it is at and the states that wake there
    foci = ('fog0', 'state0', 'fog1', 'state1', 'fog2a', 'fog2b', 'fog3a', 'fog3b', 'flash0', 'state0', 'flash1',
            'state3', 'spin', 'state1', 'stars', 'spin', 'state0', 'misc', 'stars', 'flash1', 'state0', 'misc',
            'fog2b', 'state1', 'state3')
    focus = foci[_call() % len(foci)]
    state = rng.choice((2, 2, 3, 3, 4, 200))
    timer = rng.choice((1, 99, 101, 0x5A, 0x5B, 0x117, 0x118, 0xFA, 0xFB, 0x154, 0x155, 499, 501, 0xFFFF,
                        rng.randint(0, 600), rng.randint(0, 600)))
    fs = rng.choice((0, 1, 2, 3, 4))
    ftime = rng.choice((0.0, 0.5, 0.94, 0.95, 0.96, 0.99, 1.0, 1.5, 0.07, 0.08, 0.09, 0.995, 0.999, rng.uniform(0, 1.2)))
    fl = rng.choice((0, 1, 1, 1, 2, 3))
    glow_on = rng.choice((0, 1))
    if focus == 'fog0':
        timer, fs = 0, 0
    elif focus == 'fog1':
        timer, fs, glow_on = 0x10E, 1, 0
    elif focus == 'fog2a':
        fs, ftime, timer = 2, 0.95 if _call() == 4 else rng.choice((0.0, 0.5, 0.94)), 0x5A
    elif focus == 'fog2b':
        fs, ftime = 2, (1.0, 0.96)[_call() % 2]
    elif focus == 'fog3a':
        fs, ftime, timer = 3, rng.choice((0.0, 0.05, 0.079)), 0x118
    elif focus == 'fog3b':
        fs, ftime, timer = 3, 0.08 if _call() == 7 else rng.choice((0.5, 0.995, 0.999, 1.0, 1.2)), 0x117
    elif focus == 'flash0':
        timer, fl = 100, 0
    elif focus == 'flash1':
        timer, fl = rng.choice((0x127, 0x126, 0x128)), 1
        if _call() == 10:
            timer = 0x126
        elif _call() == 19:
            timer = 0x127
    elif focus == 'state3':
        timer, state = 500, 3
    elif focus == 'spin':
        timer = 0x5B if _call() == 12 else rng.randint(0x5B, 0x117) | 1
    elif focus == 'stars':
        timer = {14: 0xFA, 18: 0x154}.get(_call(), rng.randint(0xFB, 0x160))
    elif focus == 'misc' and _call() == 21:
        timer = 0xFB
    elif focus == 'state0':
        state = 0
        t.poke8(PLAYERS, {1: 1, 9: 3, 16: 2, 20: 0}.get(_call(), rng.choice((0, 1, 2, 3))))
    elif focus == 'state1':
        state = 1
    p8(0, state)
    p8(0x34, {17: 2, 11: 1}.get(_call(), 0))
    path = snap.r32(w + 0x10)
    length = snap.rf(path + 4)
    if focus == 'state0' and _call() == 1:
        pf(8, 1050.0)
    elif focus == 'state1' and _call() == 3:
        pf(8, 1125.0)
    elif focus in ('state0', 'state1'):
        pf(8, 1200.0)
    elif state == 0:
        pf(8, rng.choice((1049.0, 1050.0, 1050.5, 1051.0, 1200.0, 1200.0, 1200.0)))
    elif state == 1:
        pf(8, rng.choice((1124.0, 1125.0, 1125.5, 1200.0, 1200.0)))
    else:
        pf(8, rng.choice((0.0, 100.0, length - 1, length, length + 5, rng.uniform(0, length))))
    p16(2, timer)
    k = _call()
    # the ships (player places and the roll's angle before this frame's 192): the angle's limits are met by each
    pl0, pl1, ang = SHIPS_BY_CALL.get(k, ((0, 1, 0xFF)[k % 3], (0, 1, 0xFF)[k // 3 % 3], None))
    p8(0x35, pl0)
    p8(0x36, pl1)
    t.poke8(cam + 1, k // 2 % 2)
    for ship in ships:
        t.poke32(ship + 0x30, rng.randint(1, 100000))
        t.pokef(ship + 0x68, rng.uniform(-30, 30))
        t.pokef(ship + 0x6C, rng.uniform(-30, 30))
    pf(4, rng.choice((0.0, 0.5, 0.97, 1.0, 0.3, 0.0)))
    pf(0xC, rng.choice((0.0, 0.01, 0.03, 0.04, 0.5, 2.0, 16.0)))
    # the ships' roll
    p8(0x140, {3: 2, 13: 0}.get(k, 1))
    if ang is None:
        ang = (0x1000, 0x2000, 0x2040, 0x3F00, 0x4000, 0x5000, 0x5F40, 0x6000, 0x3FFF, 0x2001, 0x7000, 0)[k * 7 % 12]
    t.poke32(w + 0x144, ang)
    # the glow
    p8(0x68, fl)
    pf(0x6C, rng.uniform(0, 1))
    pf(0x70, rng.choice((0.0, 3.99, 4.0, 2.0, rng.uniform(0, 5))))
    p8(0x69, 254 if _call() == 10 else rng.choice((0, 253, 254, 255, rng.getrandbits(8))))
    pf(0xE4, rng.choice((0.0, 49.5, 50.0, 51.0, rng.uniform(0, 100))))
    p8(0xE8, glow_on)
    pf(0xEC, rng.choice((15.0, 2.5, 2.75, 2.0, 1.0, rng.uniform(0, 16))))
    # the fog
    p8(0x43, fs)
    pf(0x50, ftime)
    for off in (0x38, 0x3C, 0x44, 0x48):
        pf(off, rng.uniform(-400, 0))
    for off in (0x40, 0x41, 0x42, 0x4C, 0x4D, 0x4E):
        p8(off, rng.getrandbits(8))
    # the spins and the stars
    pf(0xF8, {12: 0.075, 15: 0.07500001}.get(k, rng.choice((0.076, 0.5, 0.074, 0.0))))
    pf(0xFC, {12: 0.0175, 15: 0.01749}.get(k, rng.choice((0.0174, 0.0, 0.0176))))
    pf(0xF4, rng.uniform(0, 100))
    p8(0x74, 3 if k in (14, 18, 21) else rng.choice((0, 0, 3, 255, 1, 2, rng.getrandbits(8))))
    pf(0x78, rng.choice((20.0, 20.1, 19.9, 50.0, rng.uniform(10, 60))))
    return [w]

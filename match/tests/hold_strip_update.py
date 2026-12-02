"""tests for match/src/hold_strip_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The strip's work (0x3C4
bytes after its 0x18-byte task header) is built per call from CASES (its state, count, alpha, wait, direction, rate, heading,
aim, speed, head, flags and place; the core's place is a buffer DAT_8c200e18 points at). The matrix calls and njCalcPointEx
(which writes what the test chooses to where it is told) and piece_spawn are recorders (_Calls: their arguments are logged and
compared); atan2f, angle_diff, njSin, njCos, rand_f and task_end run as the game's own. The game's dx*dx + dy*dy uses
fmac: the check allows for its unrounded product."""
import random
import struct

from model import _Calls

TARGET_PTR = 0x8C200E18
CAM_PTR = 0x8C1E7E90
PATH = 0x8C1E7E68               # the stage path's angles (+0x144), the fourth (+0x150), its place (+0x154)
A = dict(njPushMatrixEx=0x8C05A460, njPopMatrixEx=0x8C05A2DC, njTranslateEx=0x8C05D1F4, njRotateX=0x8C05A9A0,
         njRotateY=0x8C05AA34, njRotateZ=0x8C05AAD0, njCalcPointEx=0x8C03C5E4, piece_spawn=0x8C08C4F4)
UNREACHED = {'hold_strip_update': 'the ribbon is made only with a count of 2 or more, so its point count (twice it, or 32) is never 0: '
                                  'the test before the loop (8C0CECC4) never skips it'}
SIGS = {}
THIRD = 1.0 / 3.0


def _D(**o):
    return o


def _cases():
    c = []
    # state 0, near or far, the wait, the first frame of a direction
    for (dx, dy) in ((3.0, 3.0), (9.99, 0.0), (10.0, 0.0), (0.0, -10.0), (0.0, 0.0), (-7.0, 7.0), (40.0, -30.0)):
        for wait in (0, 5):
            c.append(_D(state=0, dx=dx, dy=dy, wait=wait, count=3))
    # the turn: dir, rate and the difference (angle 0x1000 and the aim), around rate and 0x2800
    for dr in (0, 1, 2):
        for rate in (0x100, 0x2FF, 0x300, 0x3FF, 0x400):
            for diff in (1, -1, 2, 0x50, 0x100, 0x101, 0x2FF, 0x300, 0x400, 0x500, 0x2800, 0x2801, 0x6000, 0x7FFF, -0x50, -0x101,
                         -0x2800, -0x2801, -0x7000, 0, 0x8000, 0xA000):
                c.append(_D(state=0, wait=3, dir=dr, rate=rate, angle=0x1000, aim=(0x1000 + diff) & 0xFFFFFFFF,
                            speed=2.0, count=5, dx=60.0, dy=20.0))
    # the speed's limits
    for sp in (0.1, 0.2, THIRD, 0.34, 1.0, 3.0, 4.0, 4.1, 5.0, 7.0):
        for diff in (0x100, 0x2800, 0x3000):
            c.append(_D(state=0, wait=2, dir=1, rate=0x200, angle=0, aim=diff, speed=sp, count=4, dx=50.0, dy=0.0))
    # the history: each head, with the count that fills the ribbon
    for head in range(16):
        for count in (0, 1, 2, 7, 14, 15, 16):
            if (head + count) % 3 == 0 or count in (15, 16):
                c.append(_D(state=0, head=head, count=count, wait=0))
    for count in (-1, 0, 1, 2, 3, 15, 16):
        c.append(_D(state=0, count=count, dx=2.0, dy=0.0))
    # arriving and the pieces: the flag, the count
    for fl in (0, 1, 2, 3):
        for count in (0, 1, 2, 3, 4, 9, 16):
            c.append(_D(state=1, flags=fl, count=count))
            c.append(_D(state=0, flags=fl, count=count, dx=1.0, dy=-1.0))
    # state 2: the alpha and the count
    for al in (0, 1, 15, 16, 17, 31, 32, 200, 255):
        for count in (-1, 0, 1, 2, 3, 8, 16):
            c.append(_D(state=2, alpha=al, count=count))
    for head in (0, 5, 15):
        for count in (2, 3, 6, 16):
            c.append(_D(state=2, alpha=100, count=count, head=head))
            c.append(_D(state=1, alpha=100, count=count + 1, head=head))
    # the end without a ribbon
    for st in (0, 1, 2):
        for count in (-3, 0, 1):
            c.append(_D(state=st, count=count))
    c += [_D(), _D(), _D(), _D(), _D(), _D()]
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def hold_strip_update(t):
    t.ret = None
    i = _index(t, 'hold_strip_update')
    o = CASES[i % len(CASES)]
    rng = t.rng
    f = lambda x: struct.unpack('<I', struct.pack('<f', x))[0]
    tx, ty = rng.uniform(-150.0, 150.0), rng.uniform(-150.0, 150.0)
    target = t.words([f(tx), f(ty), f(rng.uniform(-10.0, 10.0))])
    t.poke32(TARGET_PTR, target)
    cam = bytearray(rng.getrandbits(8) for _ in range(0xA0))
    struct.pack_into('<i', cam, 8, rng.randint(50, 400))
    struct.pack_into('<f', cam, 0x94, rng.uniform(-200.0, 200.0))
    t.poke32(CAM_PTR, t.bytes(bytes(cam)))
    for k in range(3):
        t.poke32(PATH + 4 * k, rng.randint(-0x8000, 0x8000))
    t.poke32(PATH + 0x0C, rng.randint(-0x4000, 0x4000))
    for k in range(3):
        t.pokef(PATH + 0x10 + 4 * k, rng.uniform(-50, 50))
    c1, c2, c3 = _Calls(t), _Calls(t), _Calls(t)
    c1.replace(A['njPushMatrixEx'], '', tag=1)
    c1.replace(A['njPopMatrixEx'], '', tag=2)
    c1.replace(A['njTranslateEx'], 'b12', tag=3)
    c1.replace(A['njRotateX'], 'ii', tag=4)
    c1.replace(A['njRotateY'], 'ii', tag=5)
    c1.replace(A['njRotateZ'], 'ii', tag=6)
    c2.replace(A['njCalcPointEx'], 'b12p', tag=7, put=((1, [f(rng.uniform(-30.0, 30.0)) for _ in range(3)]),))
    c3.replace(A['piece_spawn'], 'ipb12ff', tag=8)
    b = bytearray(rng.getrandbits(8) for _ in range(0x3C4))
    for off in range(0x24, 0xB0, 4):
        struct.pack_into('<f', b, off, rng.uniform(-200.0, 200.0))
    for off in range(0xB0, 0x3C4, 4):
        if rng.random() < 0.5:
            struct.pack_into('<f', b, off, rng.uniform(-200.0, 200.0))

    def s(off, fmt, *v):
        struct.pack_into(fmt, b, off, *v)

    s(0x00, '<B', rng.randint(0, 1))
    s(0x01, '<B', o.get('dir', rng.randint(0, 2)))
    s(0x02, '<B', o.get('state', rng.randint(0, 2)))
    s(0x03, '<B', o.get('head', rng.randint(0, 15)))
    s(0x04, '<b', o.get('count', rng.randint(2, 16)))
    s(0x05, '<B', o.get('alpha', rng.choice((255, 200, 100, 17, 16, 5))))
    s(0x06, '<B', o.get('wait', rng.choice((0, 0, 1, 5, 16))))
    s(0x07, '<B', o.get('flags', rng.randint(0, 3)))
    s(0x08, '<i', o.get('rate', rng.choice((0x100, 0x200, 0x300, 0x400))))
    s(0x0C, '<i', o.get('angle', rng.randint(-0x20000, 0x20000)))
    s(0x10, '<I', o.get('aim', rng.getrandbits(32)) & 0xFFFFFFFF)
    s(0x14, '<f', o.get('speed', rng.uniform(0.2, 5.0)))
    if 'dx' in o:
        x, y = tx + o['dx'], ty + o['dy']
    else:
        x, y = tx + rng.uniform(-80.0, 80.0), ty + rng.uniform(-80.0, 80.0)
    s(0x18, '<f', x)
    s(0x1C, '<f', y)
    work = t.bytes(bytes(0x18) + bytes(b)) + 0x18
    return [work]


hold_strip_update.calls = len(CASES)

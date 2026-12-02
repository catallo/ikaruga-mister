"""tests for match/src/rank_board_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The work (0x21C bytes after
the task's header) is made per call from CASES: the phase, the bar's side, the lists' chapters and difficulties, the next list,
hold, bar place, wait, shown, idle count, demo, the phase 1 count; and around it the two pads' pressed words (Pad blobs at
pad1_q), the game's variables (attract, the flag at 8C174E0C, the stage byte, the difficulty, the backup's byte 0x13, the fade's
busy byte, the players' states). rank_rows_slide, rank_rows_near and rank_rows_reset run as the game's own on random rows;
fade_start and rank_timeout_make are recorders noting their arguments (_Calls)."""
import random
import struct

from common import ARENA
from model import _Calls

PADS, G_MODE, G_ATTRACT, E0C, E18 = 0x8C174D70, 0x8C174E28, 0x8C174E48, 0x8C174E0C, 0x8C174E18
FADE_BUSY, D3C, BACKUP_13, STATUS0, STATUS1 = 0x8C17540C, 0x8C1E7D3C, 0x8C1E4057, 0x8C174D8C, 0x8C174D9C
FADE_START, TIMEOUT_MAKE = 0x8C07A788, 0x8C0D32D4
SIGS = {}
UNREACHED = {'rank_board_update': 'the switch\'s test of the phase for below 0 (8C0D332A: cmp/pz on the halfword the routine has just zero-extended) never fails'}

PA = (0, 0x10, 0x20, 0x40, 0x80, 0x01, 0x08)           # the pad words that choose in phase 4 (and the 0xF bits that end it)


def _cases():
    r = random.Random(11)
    c = []

    def add(**k):
        c.append(k)
    for e in (0, 1):
        add(phase=0, e0c=e)
    for it in (0, 5, 0xE0F, 0xE10, 0xE11, 0xFFFF):
        for p1, p2 in ((0, 0), (1, 0), (0, 1), (0x100, 0), (0, 0x10000), (0x20000, 0), (0x10, 0), (0, 0x8000), (0x8, 0)):
            add(phase=1, intro=it, pr=(p1, p2))
    for d in (0, 1):
        for df in (0, 1, 2):
            add(phase=2, d3c=d, diff=df)
    cats = ((0, -1), (6, -1), (0, 6), (-1, 3), (-1, -1), (5, 11), (2, 0), (11, 10))
    # phase 3, each side: the bar's end, the lists, attract and shown, which, the cats at the edge
    for turn in (0, 2):
        edge = (377.0, 377.99, 378.0, 378.5, 380.0, -200.0) if turn == 0 else (-377.0, -377.99, -378.0, -378.5, -380.0, 200.0)
        for pn in edge:
            for ct in cats[:5]:
                add(phase=3, turn=turn, panel=pn, cat=ct, which=r.choice((0, 1)), attract=r.choice((0, 1)), shown=r.choice((0, 1)),
                    hold=r.choice((0, 1)), set=(r.randint(0, 2), r.randint(0, 2)))
        big = 378.5 if turn == 0 else -378.5
        for ct in ((9, 10), (10, 9), (10, 11), (11, 11), (9, 8), (0, 0), (-1, 10), (10, -1), (-1, -1), (1, -1), (-1, 1)):
            for wh in (0, 1):
                for sh in (0, 1):
                    add(phase=3, turn=turn, panel=big, cat=ct, which=wh, attract=1, shown=sh, hold=0)
        for at in (0, 1):
            for sh in (0, 1):
                add(phase=3, turn=turn, panel=big, cat=(3, 4), which=r.choice((0, 1)), attract=at, shown=sh, hold=r.choice((0, 1)))
    for turn in (1, 3):
        for sh in (0, 1):
            for p1 in (0, 0x8, 0x1, 0x10, 0x100, 0xF7, 0x10000):
                for wt in (1, 2, 0, -3, 300):
                    add(phase=3, turn=turn, shown=sh, wait=wt, pr=(p1, r.choice(PA)), cat=r.choice(cats), hold=r.choice((0, 1)),
                        attract=r.choice((0, 1)), demo=r.choice((0, 1)))
    for turn in (4, 5, 0xFFFF, 7):
        for hold in (0, 1):
            add(phase=3, turn=turn, hold=hold, cat=r.choice(cats), shown=r.choice((0, 1)))
    # phase 3 into phase 4 (the shown press, then the same frame's choose code with phase 4)
    for p1 in PA + (0x30, 0x50, 0xA0):
        for p2 in (0, 0x10, 0x20, 0x40, 0x80):
            add(phase=3, turn=1, shown=0, wait=5, pr=(p1, p2), cat=r.choice(cats), demo=r.choice((0, 1)), b13=r.choice((3, 0)))
    # phase 4: the pads, the demo's game, the backup's byte, the cats
    for p1 in PA:
        for p2 in PA:
            for demo in (0, 1):
                for b13 in (3, 0):
                    add(phase=4, shown=0, hold=0, pr=(p1, p2), demo=demo, b13=b13, which=r.choice((0, 1)), cat=r.choice(cats),
                        diff=r.choice((0, 1, 2)))
    for p1, p2 in ((0x10, 0), (0, 0x10), (0x20, 0), (0, 0x20), (0x40, 0), (0, 0x40), (0x80, 0), (0, 0x80)):
        for demo in (0, 1):
            for b13 in (3, 0):
                for df in (0, 1, 2):
                    for wh in (0, 1):
                        for ct in r.sample(((0, 0), (1, 1), (11, 11), (-1, 5), (5, -1), (10, 2), (0, 11)), 2):
                            add(phase=4, shown=0, hold=0, pr=(p1, p2), demo=demo, b13=b13, which=wh, cat=ct, diff=df)
    for ct in (0, 1, 2, 10, 11, 12, -1, 100):
        for wh in (0, 1):
            for p in (0x10, 0x20):
                add(phase=4, shown=0, hold=0, pr=(p, 0), which=wh, cat=(ct, 11 - ct if ct < 12 else 5), diff=1, demo=0)
    for sh in (0, 1):
        for idle in (0, 0x706, 0x707, 0x708, 0x709, 0xFFFF):
            for p in ((0, 0), (1, 0), (0, 0x100), (0x20, 0), (0x40, 0)):
                add(phase=4, shown=sh, idle=idle, hold=0, pr=p, demo=r.choice((0, 1)), which=r.choice((0, 1)))
    for ph in (4, 3, 2, 1, 0, 5, 6, 0xFFFF):
        for p in ((0x10, 0), (0x1, 0), (0, 0)):
            add(phase=ph, hold=1, pr=p, shown=1, idle=0x800)
    # phase 5 and the end: the scene goes on when the fade is over
    for ph in (5, 0xFFFF, 6, 4):
        for hold in (0, 1):
            for fb in (0, 1):
                for at in (0, 1):
                    for st in ((0, 0), (2, 0), (0, 2), (1, 3), (2, 2)):
                        add(phase=ph, hold=hold, fade_busy=fb, attract=at, status=st, pr=(0, 0), shown=0)
    for ph in (3, 4, 5):
        add(phase=ph, hold=0, pr=(0, 0), shown=0, fade_busy=0, attract=0, status=(2, 2))
    # random
    for _ in range(80):
        add(phase=r.randint(0, 5), turn=r.randint(0, 3), hold=r.choice((0, 0, 1)),
            cat=(r.choice((-1, 0, 5, 10, 11)), r.choice((-1, 0, 6, 11))),
            pr=(r.choice(PA + (0x1, 0x100)), r.choice(PA)), shown=r.choice((0, 1)), demo=r.choice((0, 1)), which=r.choice((0, 1)),
            attract=r.choice((0, 1)), wait=r.choice((1, 2, 10, 300)), panel=r.uniform(-400, 400), b13=r.choice((3, 0)),
            diff=r.choice((0, 1, 2)), idle=r.choice((0, 5, 0x707, 0x708)), fade_busy=r.choice((0, 1)), e0c=r.choice((0, 1)),
            intro=r.choice((0, 0xE10, 0xE11)), status=(r.choice((0, 2)), r.choice((0, 2))), d3c=r.choice((0, 1)))
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _rows(r):
    out = b''
    for n in range(42):
        out += struct.pack('<HHfBBBB', r.choice((0, 1, 2, 3, 4, 0, 1, r.getrandbits(16))), r.getrandbits(16),
                           r.uniform(-300.0, 500.0), r.choice((0, 255, r.getrandbits(8))), r.choice((0, 255, r.getrandbits(8))),
                           r.getrandbits(8), r.getrandbits(8))
    return out


def rank_board_update(t):
    t.ret = None
    o = CASES[_index(t, 'rank_board_update') % len(CASES)]
    r = t.rng
    t.poke8(G_ATTRACT, o.get('attract', r.randint(0, 1)))
    t.poke8(E0C, o.get('e0c', r.randint(0, 1)))
    t.poke8(E18, o.get('diff', r.choice((0, 1, 2))))
    t.poke8(D3C, o.get('d3c', r.randint(0, 1)))
    t.poke8(BACKUP_13, o.get('b13', r.choice((3, 0, 1))))
    t.poke8(FADE_BUSY, o.get('fade_busy', r.randint(0, 1)))
    t.poke8(G_MODE, r.choice((0, 1, 7)))
    st = o.get('status', (r.choice((0, 1, 2, 3)), r.choice((0, 1, 2, 3))))
    t.poke32(STATUS0, st[0])
    t.poke32(STATUS1, st[1])
    for k, p in enumerate(o.get('pr', (r.choice(PA), r.choice(PA)))):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, p)
        t.poke32(PADS + 4 * k, a)
    c = _Calls(t)
    c.replace(FADE_START, 'iiiii', tag=1)
    c.replace(TIMEOUT_MAKE, '', tag=2)
    cat = o.get('cat', (r.choice((-1, 0, 3, 6, 11)), r.choice((-1, 0, 4, 6, 11))))
    st_ = o.get('set', (r.randint(0, 2), r.randint(0, 2)))
    b = bytearray(_rows(r))
    b += struct.pack('<HHhhhhHHfiBBHBBHB3s', o.get('phase', 0), o.get('turn', 0), cat[0], cat[1], st_[0], st_[1],
                     o.get('which', r.randint(0, 1)), o.get('hold', 0), o.get('panel', r.uniform(-400.0, 400.0)),
                     o.get('wait', r.choice((1, 2, 300))), o.get('shown', r.randint(0, 1)), r.getrandbits(8),
                     o.get('idle', r.choice((0, 1, 0x707))), o.get('demo', r.randint(0, 1)), r.getrandbits(8),
                     o.get('intro', r.choice((0, 5, 0xE10))), r.getrandbits(8), bytes(r.getrandbits(8) for _ in range(3)))
    assert len(b) == 0x21C, len(b)
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]


rank_board_update.calls = len(CASES)

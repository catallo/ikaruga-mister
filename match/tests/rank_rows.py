"""tests for match/src/rank_rows.c (tools/difftest.py; match/GUIDE.md says how they are written). The ranking's 21 rows
(12 bytes each) are built per call: each row's state (0 to 4, all of them in every call), its place, its levels and its
slide, the unknown bytes junk. The routines are pure: each runs as the game's, nothing is shallow."""
import struct

SIGS = {}


def _rows(t, states, ys=None, alphas=None, slides=None):
    """21 rows: state (+0), place (+4), level (+8) and slide (+9) as given, the rest junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(21 * 12))
    for i in range(21):
        o = 12 * i
        struct.pack_into('<H', b, o, states[i])
        struct.pack_into('<f', b, o + 4, ys[i] if ys else t.rng.uniform(-300, 300))
        b[o + 8] = alphas[i] if alphas else t.rng.randint(0, 255)
        b[o + 9] = slides[i] if slides else t.rng.randint(0, 255)
    return t.bytes(bytes(b))


def rank_rows_reset(t):
    """every state 0 to 4 in the rows, and levels and slides random: the sliding in and holding rows are shown, the
    sliding out ones hidden, the rest left alone"""
    t.ret = None
    return [_rows(t, [t.rng.randint(0, 4) for _ in range(21)])]


def rank_rows_near(t):
    """the rows waiting (0 or 3) or not, their places near the bar or far from it, the bar's height both signs and
    small or large: a row goes on a state when its place is within the reach"""
    t.ret = None
    top = t.f(-200, 200)
    height = t.f(-120, 120)
    states = [t.rng.choice((0, 3, 1, 2, 4)) for _ in range(21)]
    ys = [t.rng.uniform(-300, 300) if t.rng.random() < 0.5 else t.rng.uniform(-30, 30) for _ in range(21)]
    return [top, height, _rows(t, states, ys=ys)]


def rank_rows_slide(t):
    """every state 0 to 4 in the rows, with levels and slides near their ends: the level rises to 255 and the slide
    to 255 (1), the slide falls to 0 (2), the level falls to 0 (4); the steps are capped at 18 and 24 both ways"""
    t.ret = None
    states = [t.rng.randint(0, 4) for _ in range(21)]
    alphas = [t.rng.choice((t.rng.randint(0, 255), t.rng.randint(230, 255), t.rng.randint(0, 20))) for _ in range(21)]
    slides = [t.rng.choice((t.rng.randint(0, 255), t.rng.randint(230, 255), t.rng.randint(0, 20))) for _ in range(21)]
    return [_rows(t, states, alphas=alphas, slides=slides)]

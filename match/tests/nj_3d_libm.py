"""tests for match/src/nj_3d_libm.c (tools/difftest.py; match/GUIDE.md says how they are written). frexpf takes a float
(zero, an infinity, a NaN, a denormal, and the normal numbers of both signs) and writes its exponent through a pointer:
the pointer's word is compared. c_errno is the game's own global, set by the infinity and NaN cases. in_ldexps takes a
float and an exponent, through its whole range (the results out of the normal range included); in_fmods a dividend and a
divisor, with the special values, and the quotients under 2^23, between 2^23 and 2^31, and above 2^31."""
import math

_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _special(t):
    """an infinity, a NaN, zero, a denormal, or None (a normal number)"""
    k = t.rng.randrange(12)
    if k == 0:
        return 0.0
    if k == 1:
        return t.rng.choice((-0.0, 1e-40, -1e-40))
    if k == 2:
        return math.inf
    if k == 3:
        return -math.inf
    if k == 4:
        return math.nan
    return None


def _value(t):
    """a float: a special value now and then, else a normal number of any size"""
    s = _special(t)
    if s is not None:
        return s
    return t.rng.uniform(-1e5, 1e5) * 10.0 ** t.rng.randrange(-30, 31)


def frexpf(t):
    t.ret = 'fr0'
    x = _value(t)
    F = type(t.f(0.0, 0.0))             # a float argument with the value x itself (inf and nan too)
    return [F(x), t.buf(4)]


# (x, n) in turn over the 25 calls: the exponent's boundaries (the result's exponent 0, 1, 254, 255), the special
# values, and the results out of range either way
_LDEXP = [(1.5, 0), (1.5, -1), (-3.0, 10), (1.5, 128), (1.5, 127), (1.5, -126), (1.5, -127), (-1.5, 128),
          (-1.5, -127), (1e30, 200), (1e30, -1000), (-1e30, 300), (1e-30, -200), (math.inf, 3), (-math.inf, -3),
          (math.nan, 2), (0.0, 5), (-0.0, -5), (1e-40, 3), (-1e-40, -3), (6.0, 1), (-6.0, -1), (0.75, 40),
          (-0.5, -40), (3.0, 0)]


def in_ldexps(t):
    t.ret = 'fr0'
    x, n = _LDEXP[_next()]
    F = type(t.f(0.0, 0.0))
    if n is None:
        n = t.rng.randrange(-300, 300)
    return [F(x), n]


# (x, y) in turn: the special values of either, zero divisors, the quotients above 2^23 and 2^31, and normal ones
_FMODS = [(1.5, 0.125), (-3.0, 0.125), (math.inf, 0.5), (math.nan, 0.5), (2.0, math.inf), (2.0, -math.inf),
          (2.0, math.nan), (2.0, 0.0), (None, None), (1e9, 1e-3), (1e9, -1e-6), (1e5, 3e-9), (7.0, 0.125),
          (0.3, 0.125), (None, None), (5.0, -2.0), (1e-40, 1.0), (3.0, 1e-40), (math.inf, math.nan), (math.nan, 1.0),
          (None, None), (123.0, 0.125), (-9.5, 0.125), (9e9, 0.125), (0.0, 0.0)]   # None: random normal numbers


def in_fmods(t):
    t.ret = 'fr0'
    x, y = _FMODS[_next()]
    if x is None:
        x = t.rng.uniform(-1000.0, 1000.0)
        y = t.rng.uniform(0.001, 1000.0) * t.rng.choice((1.0, -1.0))
    F = type(t.f(0.0, 0.0))
    return [F(x), F(y), t.buf(4)]

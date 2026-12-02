"""tests for match/src/nj_3d_atan.c (tools/difftest.py; match/GUIDE.md says how they are written). The arctangent's
own routines run deep: the reduction (in_fmods), the exponent (in_ldexps) and the polynomial are the game's own code, which
the test checks through the arctangent's inputs: zero, both infinities, NaN, 1 and -1 and their neighbours, values
below 1 (the reduction's quotients 0 to 7) and above it, and huge ones (over 2^32).

UNREACHED: in_atans' last branch (a quotient of r by 1/8 that is not 0 to 8) is never taken: r is below 1, so the
quotient is 0 to 7. atan2f's infinity branch (c_errno 0x44C) is never taken: in_atan2s gives a finite value or a NaN."""
import math

UNREACHED = {
    'in_atans': 'the reduced argument r is below 1, so its quotient by 1/8 is 0 to 7: the test for 8 (8C07650E, '
                '8C076510) and the branch for other quotients (8C076512, 8C076514) are never taken',
    'atan2f': 'in_atan2s gives a finite value (pi at most) or a NaN, never an infinity: c_errno 0x44C is never set '
              '(8C077FEA to 8C077FEE)',
}


_CALLS = [0]
# the special inputs in turn over the 25 calls (each call's count is its place in the cycle), so every branch runs:
# zero, both infinities, NaN, 1 and -1 and their neighbours, the reduction's quotients (below 1 and above), huge values
_SPECIAL = [0.0, -0.0, math.inf, -math.inf, math.nan, 1.0, -1.0, 1.0000001, -0.9999999, 0.5, -0.3, 0.07, -5e9,
            -0.12, 0.2, 3.0, -2.5, 1e10, -1e10, 0.33, -0.45, 0.7, 0.8, -0.99, 5e9]   # 25 in turn


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _x(t):
    """a float argument: the call's special input, or a random one (every third call)"""
    F = type(t.f(0.0, 0.0))
    x = _SPECIAL[_next()]
    return F(x)


def app_atans(t):
    t.ret = 'fr0'
    return [t.f(-1.0, 1.0)]


def in_atans(t):
    t.ret = 'fr0'
    return [_x(t)]


def _pair(t):
    """y and x: y the call's special input, x either one or a random number (both signs: the quadrant)"""
    y = _x(t)
    x = _x(t) if t.rng.random() < 0.5 else type(y)(t.rng.uniform(-4.0, 4.0))
    return [y, x]


def in_atan2s(t):
    t.ret = 'fr0'
    return _pair(t)


def atan2f(t):
    t.ret = 'fr0'
    return _pair(t)

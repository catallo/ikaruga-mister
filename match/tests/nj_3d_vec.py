"""tests for match/src/nj_3d_vec.c (tools/difftest.py; match/GUIDE.md says how they are written). The current matrix
(the XMTRX) is set by the same wrapper as nj_matrix's tests (its _xmtrx), which the import below installs."""
from nj_matrix import _xmtrx


def _matrix(t):
    """a matrix in memory (16 floats), or 0: the current one"""
    return 0 if t.rng.random() < 0.4 else t.floats(16, -50.0, 50.0)


def njCalcPoint(t):
    _xmtrx(t)
    return [_matrix(t), t.floats(3, -300.0, 300.0), t.buf(12)]


def njCalcVector(t):
    _xmtrx(t)
    return [_matrix(t), t.floats(3, -300.0, 300.0), t.buf(12)]


def njGetTranslation(t):
    _xmtrx(t)
    return [_matrix(t), t.buf(12)]

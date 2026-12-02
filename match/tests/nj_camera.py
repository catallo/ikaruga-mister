"""tests for match/src/nj_camera.c (tools/difftest.py; match/GUIDE.md says how they are written)."""
from nj_matrix import _xmtrx, _stack, _angle, GBR_AREA


def njCameraExLookAt(t):
    _xmtrx(t)
    eye = t.floats(3, -50.0, 50.0)
    centre = t.floats(3, -50.0, 50.0)
    up = t.floats(3, -1.0, 1.0)
    return [eye, centre, up]


def njRotateZCameraEx(t):
    _xmtrx(t)
    base = t.buf(0x400)
    t.poke32(GBR_AREA + 0x180, base)
    t.poke32(GBR_AREA + 0x184, base + 64)
    t.poke32(GBR_AREA + 0x188, base + 64)
    return [_angle(t)]

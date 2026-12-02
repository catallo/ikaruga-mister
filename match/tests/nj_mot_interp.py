"""tests for match/src/nj_mot_interp.c (tools/difftest.py; match/GUIDE.md says how they are written). njGetMotionFloat3 and
njGetMotionSangle3 are Sega's _njGetMotionFloat3 and _njGetMotionSangle3 (named without the underscore, which difftest
skips). The slot in use (8C11F0C8) is made in memory; its interpolations are the game's own routines."""
import struct

CUR = 0x8C11F0C8
ARENA = 0x8CD00000
F3, SA3 = 0x8C0592F2, 0x8C05949A
A3 = 0x8C059410
SPLINE = 0x8C0595D0


def _slot(t, fn_f3, fn_sa3):
    s = t.buf(0x48)
    t.poke32(CUR, s)
    return s


def _fkeys(t, n):
    data, k = b'', t.u32(0, 3)
    for i in range(n):
        data += struct.pack('<I3f', k, *(t.rng.uniform(-50, 50) for _ in range(3)))
        k += t.u32(1, 30)
    return t.bytes(data), k


def _skeys(t, n):
    data, k = b'', t.u32(0, 3)
    for i in range(n):
        data += struct.pack('<H3h', k, *(t.rng.randrange(-32768, 32768) for _ in range(3)))
        k += t.u32(1, 30)
    return t.bytes(data), k


def _getter(t, kind):
    s = t.buf(0x48)
    o = s - ARENA
    n = t.u32(2, 6)
    mk = _fkeys if kind == 'f' else _skeys
    keys, end = mk(t, n)
    factors = t.u32(0, 3)
    p = t.words([0 if t.rng.random() < 0.3 else keys for _ in range(4)])
    nb = t.words([n] * 4)
    frame = t.rng.uniform(0, end + 3)
    fn = t.rng.choice((F3, SPLINE)) if kind == 'f' else SA3
    struct.pack_into('<I', t.mem, o + 0x0c, p)
    struct.pack_into('<I', t.mem, o + 0x10, nb)
    struct.pack_into('<f', t.mem, o + 0x14, frame)
    struct.pack_into('<I', t.mem, o + 0x1c, factors)
    struct.pack_into('<I', t.mem, o + 0x24, fn)
    struct.pack_into('<I', t.mem, o + 0x30, SA3)
    t.poke32(CUR, s)
    t.ret = 'r0'
    return [t.buf(16)]


def njGetMotionFloat3(t):
    return _getter(t, 'f')


def njGetMotionSangle3(t):
    return _getter(t, 's')


def njMotionIntLinearF3(t):
    n = t.u32(1, 8)
    keys, end = _fkeys(t, n)
    return [keys, n, t.f(0, end + 3.0), t.buf(12)]


def njMotionIntLinearSA3(t):
    n = t.u32(1, 8)
    keys, end = _skeys(t, n)
    return [keys, n, t.f(0, end + 3.0), t.buf(6)]


def njMotionIntOverhauserF3(t):
    n = t.u32(1, 8)
    keys, end = _fkeys(t, n)
    f = t.f(0, end + 3.0)
    k = t.u32(0, 9)
    if k == 0:                          # a key above 2^31 for the one the frame is after
        struct.pack_into('<I', t.mem, keys - ARENA, 0x80000000)
    elif k == 1:                        # a frame above 2^31
        f = t.f(2147483700.0, 2147484000.0)
    elif k == 2 and n > 1:              # two keys at one frame, or the second before the first
        struct.pack_into('<I', t.mem, keys + 16 - ARENA, 0)
    return [keys, n, f, t.buf(12)]


def _ikeys(t, n, words):
    """keys of a frame word and `words` 32-bit words each (the angles of a motion file: 8 bytes for one, 16 for three); the
    frames rise. Returns the keys' address and the last frame."""
    data, k = b'', t.u32(0, 3)
    for _ in range(n):
        data += struct.pack('<I', k) + b''.join(struct.pack('<I', t.rng.getrandbits(32)) for _ in range(words))
        k += t.u32(1, 30)
    return t.bytes(data), k


def _qkeys(t, n):
    """quaternion keys (20 bytes: the frame, then w, x, y, z)"""
    data, k = b'', t.u32(0, 3)
    for _ in range(n):
        data += struct.pack('<I4f', k, *(t.rng.uniform(-1, 1) for _ in range(4)))
        k += t.u32(1, 30)
    return t.bytes(data), k


def _ekeys(t, n):
    """event keys (4 bytes: a 16-bit frame, a 16-bit event word)"""
    data, k = b'', t.u32(0, 3)
    for _ in range(n):
        data += struct.pack('<HH', k, t.rng.randrange(0, 65536))
        k += t.u32(1, 30)
    return t.bytes(data), k


def _new_getter(t, mk):
    """the slot in use, with a key array of each factor (or none) from mk, and the three interpolations the game's own"""
    s = t.buf(0x48)
    o = s - ARENA
    n = t.u32(2, 6)
    keys, end = mk(t, n)
    factors = t.u32(0, 3)
    p = t.words([0 if t.rng.random() < 0.3 else keys for _ in range(4)])
    nb = t.words([n] * 4)
    frame = t.rng.uniform(0, end + 3)
    struct.pack_into('<I', t.mem, o + 0x0c, p)
    struct.pack_into('<I', t.mem, o + 0x10, nb)
    struct.pack_into('<f', t.mem, o + 0x14, frame)
    struct.pack_into('<I', t.mem, o + 0x1c, factors)
    struct.pack_into('<I', t.mem, o + 0x24, F3)
    struct.pack_into('<I', t.mem, o + 0x28, A3)
    struct.pack_into('<I', t.mem, o + 0x30, SA3)
    t.poke32(CUR, s)
    t.ret = 'r0'
    return [t.buf(16)]


def njGetMotionAngle3(t):
    return _new_getter(t, lambda t, n: _ikeys(t, n, 3))


def njGetMotionQuaternion(t):
    return _new_getter(t, _qkeys)


def njGetMotionEvent(t):
    return _new_getter(t, _ekeys)


def njMotionIntLinearA1(t):
    n = t.u32(1, 8)
    keys, end = _ikeys(t, n, 1)
    return [keys, n, t.f(0, end + 3.0), t.buf(4)]


def njMotionIntLinearA3(t):
    n = t.u32(1, 8)
    keys, end = _ikeys(t, n, 3)
    return [keys, n, t.f(0, end + 3.0), t.buf(12)]

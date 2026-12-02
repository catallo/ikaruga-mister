"""tests for match/src/path.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

SPLINE_SOLVE = 0x8C079900



def spline_steps(t):
    n = t.u32(2, 12)
    t.ret = 'r0'
    return [n, t.rising(n)]


def spline_slopes(t):
    n = t.u32(2, 12)
    return [n, t.floats(n, 0.5, 20.0), t.floats(n * 8), 32, t.buf(n * 56), 56]


def spline_solve(t):
    n = t.u32(3, 12)
    ts, x = [], 0.0
    for _ in range(n):
        ts.append(x)
        x += t.rng.uniform(0.5, 20.0)
    hs = [struct.unpack('<f', struct.pack('<f', ts[i + 1]))[0] - struct.unpack('<f', struct.pack('<f', ts[i]))[0]
          for i in range(n - 1)]
    t.ret = 'r0'
    return [n, t.values(ts), t.values(hs), t.floats(n * 8), 32, t.buf(n * 56), 56]


def _keys(t, n):
    data = b''
    for i in range(n):
        data += struct.pack('<I', t.rng.randrange(0x80) | (0x80 if i == n - 1 else 0))
        data += b''.join(struct.pack('<f', t.rng.uniform(-300.0, 300.0)) for _ in range(7))
    return t.bytes(data)


def path_open(t):
    # spline_solve (the game's -1 without memory) is replaced on some calls: the path is then freed, from the
    # channel that failed on; the other calls run it
    t.ret = 'r0'
    keys = _keys(t, t.u32(2, 10))
    if t.rng.random() < 0.4:
        _Calls(t).replace(SPLINE_SOLVE, '', 0xFFFFFFFF, 5)
    return [keys]


def path_eval(t):
    n = t.u32(2, 10)
    keys = _keys(t, n)
    ts, x = [], 0.0
    for _ in range(n):
        ts.append(x)
        x += t.rng.uniform(1.0, 80.0)
    path = t.words([n, 0, t.values(ts), keys, t.floats(n * 14, -3.0, 3.0)])
    out = [t.buf(12) if t.u32(0, 5) else 0, t.buf(12) if t.u32(0, 5) else 0, t.buf(4) if t.u32(0, 5) else 0]
    return [path, t.f(-10.0, ts[-1] + 10.0)] + out

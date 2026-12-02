"""tests for match/src/spray.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

SHIPS, DIFF, FLAG_1E7D2E = 0x8C1E7E88, 0x8C174E18, 0x8C1E7D2E
DEBRIS_CREATE = 0x8C090EF4
NJ_CALC_POINT_EX, NJ_PUSH, NJ_POP, NJ_ROTATE_Z = 0x8C03C5E4, 0x8C05A460, 0x8C05A2DC, 0x8C05AAD0
SIGS = {
    'debris_create': 'ib12b12>p', 'atan2f': 'ff>f', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njRotateZ': 'pi', 'njCalcPointEx': 'pp', 'chain_add': 'iip', 'FUN_8c090394': 'fipii',
    'bullet_burst_b': 'ppiff', 'piece_burst': 'fppifff',
}


def _ships(t):
    for i in range(2):
        t.poke32(SHIPS + 4 * i, t.bytes(struct.pack('<32f', *[t.rng.uniform(-30, 30) for _ in range(32)])))


def _obj(t):
    """an object: its bits 2 and 3 (the two sides, the side's ship)"""
    b = bytearray(0x40)
    b[2] = t.u32(0, 255)
    b[3] = b[2] if t.u32(0, 1) else t.u32(0, 255)
    return t.bytes(bytes(b))


def _pos(t):
    return t.floats(3, -40.0, 40.0)


def piece_burst(t):
    _ships(t)
    t.poke8(DIFF, t.rng.choice((0, 1, 1, 2, 2, 3, 200)))
    _Calls(t).replace(DEBRIS_CREATE, 'i--', ret=0, mem=[(1, 3, 0, 4), (2, 3, 0, 4)])           # the pieces are logged, not made
    _Calls(t).replace(NJ_PUSH, '')
    _Calls(t).replace(NJ_POP, '')
    _Calls(t).replace(NJ_ROTATE_Z, '-i')
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-1.0, 1.0)))[0] for _ in range(3)]
    _Calls(t).replace(NJ_CALC_POINT_EX, '--', put=((1, words),))   # the turned direction: the same in both
    return [t.f(0.0, 40.0), _obj(t), _pos(t), t.u32(0, 5), t.f(0.0, 2.0), t.f(0.0, 1.0)]


def kill_fx(t):
    t.shallow = True
    t.poke8(FLAG_1E7D2E + t.u32(0, 1), t.u32(0, 15))
    t.ret = None
    return [t.u32(0, 0xFFFF), _obj(t), _pos(t), t.u32(0, 0xFFFF), t.f(0.0, 4.0), t.u32(0, 5)]


def kill_fx_b(t):
    t.shallow = True
    t.ret = None
    return [t.u32(0, 9), _obj(t), _pos(t), t.floats(3, -2.0, 2.0), t.f(0.0, 4.0), t.u32(0, 5)]

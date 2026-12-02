"""tests for match/src/debris.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'shot_hit_create': 'ipppff', 'hit_list_add': 'ip',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njUnitMatrix': 'p',
    'polar_point': 'fip', 'sprite_draw_here_z': 'fiipi', 'absorb_puff_one': 'p', 'area_probe': 'p>i',
    'obj_init': 'piiipp', 'absorb_puff_create': 'pi', 'power_add': 'ii', 'rand16': '>i',
    'debris_create': 'ippp', 'debris_burst': 'p',
}
G_FRAME, FLAG_1D50, AREA_PROBE = 0x8C174E00, 0x8C1E7D50, 0x8C08B1E4


def _pos(t, span=40.0):
    return struct.pack('<3f', t.rng.uniform(-span, span), t.rng.uniform(-span, span), t.rng.uniform(-2.0, 2.0))


def _debris(t, kind=None, life=None, side=None, pos=None):
    """a debris's work (0x68 bytes, its task header before it)"""
    hdr = bytearray(0x18)
    addr = t.bytes(bytes(hdr))
    b = bytearray(0x68)
    b[0:12] = pos if pos is not None else _pos(t)
    struct.pack_into('<f', b, 0x0C, t.rng.uniform(0.5, 2.0))
    struct.pack_into('<3f', b, 0x10, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x1C, 0.0)
    for i in range(0x20, 0x60):
        b[i] = t.rng.getrandbits(8)
    b[0x22] = kind if kind is not None else t.u32(0, 255)
    b[0x23] = side if side is not None else (0 if t.u32(0, 1) else 8)
    struct.pack_into('<H', b, 0x28, life if life is not None else 1)
    struct.pack_into('<iI', b, 0x60, t.rng.getrandbits(16), t.rng.getrandbits(32))
    t.bytes(bytes(b))
    return addr + 0x18


def _frame(t):
    t.poke32(G_FRAME, t.u32(0, 255))
    t.poke8(FLAG_1D50, t.u32(0, 3))


SHIPS = 0x8C1E7E88


def _ships(t):
    """the two ships' places (0x80 bytes each, the floats at 0x60 to 0x68): ships_q's pointers"""
    for i in range(2):
        t.poke32(SHIPS + 4 * i, t.bytes(struct.pack('<32f', *[t.rng.uniform(-30, 30) for _ in range(32)])))


def _camera(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def debris_burst(t):
    t.shallow = True
    t.ret = None
    return [_debris(t)]


def debris_draw(t):
    t.shallow = True
    _camera(t)
    _frame(t)
    t.ret = None
    return [_debris(t)]


def debris_update(t):
    _Calls(t).replace(0x8C090D34, 'p')                 # absorb_puff_one: logged, not run
    _Calls(t).replace(0x8C09093C, 'p')                 # debris_burst: logged, not run
    kind = t.u32(0, 255)
    life = 0 if t.u32(0, 1) == 0 else 1
    if t.u32(0, 1):
        pos = struct.pack('<3f', t.rng.choice((-47.0, 47.0)), 0.0, 0.0)     # out of the field: ends
    else:
        pos = _pos(t, 25.0)
    _camera(t)
    _ships(t)
    _frame(t)
    _Calls(t).replace(AREA_PROBE, 'p', ret=0 if t.u32(0, 2) else 1)     # the area's probe: in (0) or out
    return [_debris(t, kind=kind, life=life, pos=pos)]


def debris_create(t):
    t.shallow = True
    if t.u32(0, 1):
        _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0)       # no memory: no debris
    pos = t.floats(3, -30.0, 30.0)
    if t.u32(0, 1):
        t.poke32(pos + 8, 0)                              # no z: the depth is the default
    vel = t.floats(3, -2.0, 2.0)
    return [t.u32(0, 255), pos, vel]


def debris_create_at(t):
    t.shallow = True
    pos = t.floats(3, -30.0, 30.0)
    return [t.f(0.0, 4.0), t.u32(0, 255), pos, t.u32(0, 0xFFFF)]


def obj74_draw(t):
    t.shallow = True
    _camera(t)
    _frame(t)
    t.ret = None
    b = bytearray(0x74)
    b[0:12] = _pos(t)
    struct.pack_into('<f', b, 0xC, t.rng.uniform(0.5, 2.0))
    b[0x22] = t.u32(0, 255)
    b[0x60] = t.u32(0, 255)
    struct.pack_into('<IiI', b, 0x64, t.u32(0, 0xFFFF), t.rng.getrandbits(16), t.rng.getrandbits(32))
    struct.pack_into('<I', b, 0x6C, t.u32(0, 0xFFFF))
    struct.pack_into('<I', b, 0x70, t.bytes(bytes(8)))
    return [t.bytes(bytes(b))]

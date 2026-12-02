"""tests for match/src/player.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

PADS = 0x8C174D70
G_MODE_PREV, E4C, E50, E54 = 0x8C174E24, 0x8C174E4C, 0x8C174E50, 0x8C174E54
STAGE = 0x8C1E7D24
SECTION, WAITS, FLAGS1 = STAGE + 0x15, STAGE + 0x16, STAGE + 0x27
ROTATE, KEY_B1, KEY_B2, KEY_BOMB = STAGE + 0x0C, STAGE + 0x0E, STAGE + 0x10, STAGE + 0x12
SIDES = STAGE + 0x04                # unk_02[2 + pl]: the sides
PATH_ANG, PATH_EXTRA, PATH_POS = STAGE + 0x144, STAGE + 0x150, STAGE + 0x154
SHIPS, CAM, DIR = 0x8C1E7E88, 0x8C1E7E90, 0x8C1E7E84
MASKS, COLOUR = 0x8C0E029C, 0x8C0E0290
DRAW_MATERIAL_A, DRAW_COLOR_A = 0x8C0DD9A0, 0x8C0DD998
FUN_8C08CAA0 = 0x8C08CAA0
TRANSLATION_ROT = 0x8C0796B8

SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njTranslateEx': 'p',
    'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi',
    'player_draw_path': 'p', 'player_draw_flat': 'p', 'player_model_draw': 'p',
    'player_shadow_draw': 'p', 'player_marker_draw': 'p',
    'model_draw_motion': 'fiii', 'light_point': 'ippff', 'FUN_8c08a5e4': 'ip',
    'rand_f': '>f', 'sprite_draw_here_nearer': 'fiib8i', 'sprite_draw_here_z': 'fiipi', 'translation_rot': 'p',
}


def _body(t, **kw):
    """a ship's 0x134 bytes: junk, then the fields given (offset: value)"""
    b = bytearray(t.rng.randrange(256) for _ in range(0x134))
    for off, v in kw.items():
        b[int(off)] = v
    return b


def _work(t, body):
    """a ship's work with its 0x18-byte header before it; returns its address"""
    return t.bytes(bytes(0x18) + bytes(body)) + 0x18


def _flags(t, bit):
    """a flags byte with the bit set about one time in three"""
    v = t.rng.randrange(256) & ~bit
    return v | bit if t.u32(0, 2) == 0 else v


def player_draw_q(t):
    """the ship's draw, in one of five cases chosen in turn: the first stage's start (state 4 comes in as 2), a
    player held by a continue (state 5 kept), a player who comes in (state 4 to 0), one held (4 to 5), and a ship
    in play (state 0 or 2, no change)"""
    r = t.rng
    t.shallow = True
    pl = r.choice((0, 1, 0, 1, -1))
    bit = 1 << pl if pl >= 0 else 0
    cam = t.buf(0x10)
    t.mem[cam - ARENA] = r.choice((0, 1, 1, 2))
    t.poke32(CAM, cam)
    mode = r.choice(('start', 'hold', 'in', 'held', 'play'))
    t.poke8(G_MODE_PREV, 6 if mode == 'start' else r.choice((1, 2, 7)))
    t.poke8(SECTION, 0 if mode == 'start' else r.choice((0, 1)))
    t.poke8(WAITS, 1 if mode == 'start' else r.choice((0, 2)))
    t.poke8(FLAGS1, r.randrange(256))
    t.poke8(E4C, bit | r.randrange(256) & ~bit if mode != 'play' else r.randrange(256) & ~bit)
    t.poke8(E50, r.randrange(256) & ~bit)
    t.poke8(E54, r.randrange(256) & ~bit)
    if mode == 'hold':
        t.poke8(E54, bit or 1)
    if mode == 'held':
        t.poke8(E50, bit or 1)
    state = {'start': 4, 'hold': 4, 'in': 4, 'held': 4, 'play': r.choice((0, 2, 5))}[mode]
    if mode == 'hold':
        state = 5
    body = _body(t, **{'0': _flags(t, 4), '1': _flags(t, 4), '3': state})
    body[2] = pl & 0xFF
    return [_work(t, body)]


def player_draw_path(t):
    r = t.rng
    t.shallow = True
    for i in range(3):
        t.poke32(PATH_ANG + 4 * i, r.getrandbits(16))
    t.poke32(PATH_EXTRA, r.getrandbits(16))
    for i in range(3):
        t.pokef(PATH_POS + 4 * i, r.uniform(-500.0, 500.0))
    body = _body(t)
    for i in range(3):
        struct.pack_into("<f", body, 0x60 + 4 * i, r.uniform(-500.0, 500.0))
    return [_work(t, body)]


def player_draw_flat(t):
    t.shallow = True
    cam = t.buf(0x10)
    t.poke32(CAM, cam)
    struct.pack_into('<i', t.mem, cam - ARENA + 8, t.rng.randrange(-300, 300))
    body = _body(t, **{'24': t.rng.choice((0, 0, 3, 0xFF, 0x80)), '25': 0})
    return [_work(t, body)]


def player_model_draw(t):
    r = t.rng
    t.shallow = True
    c = _Calls(t)
    at = [struct.unpack('<I', struct.pack('<f', x))[0] for x in (r.uniform(-50, 50), r.uniform(-50, 50),
                                                                  r.uniform(-50, 50))]
    c.replace(TRANSLATION_ROT, 'p', 0, 1, put=((0, at),))
    t.pokef(DRAW_MATERIAL_A, r.uniform(0, 1))
    body = _body(t, **{'24': _flags(t, 1), '68': r.choice((0, 1, 2, 3, 0, 1)), '15': r.randrange(16)})
    body[0x44] = r.choice((0, 1, 2, 1, 3))
    body[6] = r.choice((0, 1, 0, 2))
    return [_work(t, body)]


def player_shadow_draw(t):
    r = t.rng
    t.shallow = True
    body = _body(t, **{'6': r.choice((0, 1)), '24': r.choice((0, 1, 2, 3))})
    struct.pack_into('<f', body, 0x40, r.uniform(0.5, 8.0))
    return [_work(t, body)]


def player_marker_draw(t):
    r = t.rng
    t.shallow = True
    m = r.choice((0, 1, 5, 14, 15, 16, 40, 166, 167, 200, 0xFFFF))
    body = _body(t, **{'2': r.choice((0, 1, 0, 2))})
    struct.pack_into('<H', body, 0x18, m)
    return [_work(t, body)]


def player_clear_input(t):
    r = t.rng
    pl = r.choice((0, 1))
    for i in range(2):
        t.poke32(SHIPS + 4 * i, _work(t, _body(t)))
    for i in range(4):
        t.poke8(DIR + i, r.randrange(256))
    return [pl]


def _pad(t, pl):
    a = t.buf(0x34)
    r = t.rng
    on, pressed = r.getrandbits(16), r.getrandbits(16)
    off = r.getrandbits(16) if r.random() < 0.5 else r.getrandbits(3)
    struct.pack_into('<III', t.mem, a - ARENA + 8, on, off, pressed)
    t.poke32(PADS + 4 * pl, a)


def player_input_q(t):
    r = t.rng
    pl = r.choice((0, 1))
    _pad(t, 0)
    _pad(t, 1)
    t.poke8(ROTATE + pl, r.choice((0, 1)))
    t.poke8(KEY_B1 + pl, r.choice((0, 1, 2, 3, 4, 5, 6, 7, 8)))
    t.poke8(KEY_B2 + pl, r.choice((0, 1, 2, 3, 4, 5, 6, 7, 8)))
    t.poke8(KEY_BOMB + pl, r.choice((8, 8, 6, 7, 0, 3)))
    for i in range(4):
        t.poke8(DIR + i, r.randrange(256))
    f0, f1 = r.randrange(256), r.randrange(256)
    if r.random() < 0.7:
        f0 &= ~3
    if r.random() < 0.7:
        f1 &= ~3
    f1 = f1 | 0x40 if r.random() < 0.3 else f1 & ~0x40
    body = _body(t, **{'8': r.choice((0, 1, 2, 3, 3, 0)), '9': r.choice((0, 1, 2, 0)),
                       '10': r.choice((0, 1, 2, 0)), '11': r.choice((0, 1)), '12': r.choice((0, 1))})
    body[0], body[1], body[2] = f0, f1, pl
    return [_work(t, body)]


def player_effect_create(t):
    r = t.rng
    c = _Calls(t)
    c.replace(FUN_8C08CAA0, 'pi', 0, 1, mem=((0, 14, 0x20, 4),))
    pl = r.choice((0, 1))
    for i in range(2):
        t.poke32(SHIPS + 4 * i, _work(t, _body(t, **{'6': r.choice((0, 1, 2, 0))})))
    return [pl]


def player_mode_set(t):
    r = t.rng
    side = r.choice((0, 1, 2, 0, 1))
    body = _body(t, **{'2': r.choice((0, 1, 0)), '6': side})
    return [_work(t, body)]

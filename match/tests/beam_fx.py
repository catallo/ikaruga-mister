"""tests for match/src/beam_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njSin': 'i>f', 'rand_f': '>f', 'draw_blend': 'i',
    'njDrawPolygon2DExStart': 'i', 'njDrawPolygon2DExSetData': 'pi', 'njDrawPolygon2DExEnd': '',
    'sprite_draw_pos': 'iib20i>i', 'sprite_draw_3d': 'iipi>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njUnitMatrix': 'p', 'njRotateZ': 'pi', 'njTranslateEx': 'p', 'snd_midi_play': 'pi>i',
    'glide_create': 'pp', 'FUN_8c08d188': 'pp',
}


def _work(t, n, fields=()):
    hdr = t.bytes(bytes(0x18))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return hdr + 0x18


def _beam_fields(t):
    return [
        (0, '<BB', (t.rng.choice((0, 0x10, 0x20, 0x40, 0xFF)), t.rng.choice((0, 0x30, 0x50, 0x51, 0x9F)))),
        (2, '<H', (t.rng.choice((0, 0x10, 0x11, 0x20, 0x21, 0x30, 0x131, 0x132, 0x140)),)),
        (4, '<i', (t.rng.choice((0, 0x3000, 0x3F00, 0x3FFF, 0x4000)),)),
        (0x1C, '<3f', (t.rng.uniform(-5, 5), t.rng.uniform(-5, 5), t.rng.uniform(0, 2))),
        (0x28, '<f', (t.rng.choice((0.0, 10.0, 71.9, 40.0, 72.0)),)),
    ]


def beam_create(t):
    t.shallow = True                # the sounds need the sound driver: noted, not run
    return [t.u32(0, 0xFFFF)]


def beam_update(t):
    w = _work(t, 0x6C, fields=_beam_fields(t))
    return [w]


def beam_draw(t):
    t.shallow = True
    w = _work(t, 0x6C, fields=_beam_fields(t))
    return [w]


def spin_draw(t):
    t.shallow = True
    t.poke32(0x8C174E04, t.rng.choice((0, 1, 2, 3, 0x7F)))     # g_frame_run: its low bit picks the sprite
    w = _work(t, 0x40, fields=[(0, '<BB', (t.rng.choice((0, 0x80, 0xFF)), t.u32(0, 7))),
                               (0x28, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 1.0)),
                               (0x34, '<2f', (t.rng.uniform(0.5, 2), t.rng.uniform(0.5, 2)))])
    return [w]

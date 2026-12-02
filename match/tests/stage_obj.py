"""tests for match/src/stage_obj.c (tools/difftest.py; match/GUIDE.md says how they are written). A stage object's work
(0x1C bytes, its task header before it). The make is deep (task_create runs); the draw is shallow (sprite_draw_pos)."""
import struct

G_FRAME = 0x8C174E00

SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'sprite_draw_pos': 'iib12i>i'}


def _obj(t, state, alpha, hold, wait):
    """a stage object's work with its header before it"""
    w = bytearray(0x1C)
    w[0] = state
    w[1] = alpha
    struct.pack_into('<HH', w, 2, hold, wait)
    struct.pack_into('<3f', w, 8, t.rng.uniform(-300, 300), t.rng.uniform(-300, 300), t.rng.uniform(1, 2))
    struct.pack_into('<II', w, 0x14, t.rng.choice((0x50000, 0x5000A, 0x5000B, 0x50107)), t.rng.choice((0x24000000, 0x14000000)))
    return t.bytes(bytes(0x18) + bytes(w)) + 0x18


def stage_obj_make(t):
    """the make: place 320 less x, 240, z 1.0019, fields as given; the task made on list 0"""
    return [t.f(-400.0, 400.0), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFFFFFF), t.u32(0, 0xFFFF), t.u32(0, 0xFFFF)]


def stage_obj_update(t):
    """each state: wait (0 and more frames), fade in (alpha 0 to 255 and past), hold (0 to 2 frames), fade out to 0 and
    end (alpha 15 ends it), and a state past 3, which does nothing"""
    t.ret = None
    r = t.rng
    state = r.randrange(5)
    alpha = r.choice((0, 15, 30, 240, 255, 255, 225, 15, r.randrange(256)))
    if state == 1 and r.random() < 0.5:
        alpha = r.choice((255, 240))
    return [_obj(t, state, alpha, r.choice((0, 1, 1, 2, 5)), r.choice((0, 0, 1, 3)))]


def stage_obj_draw(t):
    """the draw: the alpha into the two colours, the sprite at its place (when not one of 0x5000A/B in the last 8 frames)"""
    t.shallow = True
    t.ret = None
    t.poke32(G_FRAME, t.rng.choice((23, 24, 31, 0, 56, 55, 0x18 + 32 * t.rng.randrange(4), t.rng.getrandbits(32))))
    return [_obj(t, 1, t.rng.randrange(256), 0, 0)]

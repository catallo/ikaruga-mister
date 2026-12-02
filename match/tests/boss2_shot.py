"""tests for match/src/boss2_shot.c (tools/difftest.py; match/GUIDE.md says how they are written). The shot's model
and its task (shot_model_make, the task maker, spiral_make) and its sounds, the aim and the angle difference are
recorders (_Calls) that give back what the test chooses; the update's own steps run deep."""
import struct

from model import _Calls
from common import ARENA

TASK_CREATE = 0x8C079314
SHOT_MODEL_MAKE = 0x8C0A98F4
SPIRAL_MAKE = 0x8C0A9C1C
MODEL_NODES_OPEN = 0x8C07AC60
LBEAM_MAKE = 0x8C0939E4
SND_MIDI_PLAY, SND_SHOT_PLAY, SND_SHOT_FADE, SND_MIDI_PLAYING = 0x8C07DD44, 0x8C07E1B0, 0x8C07E3B4, 0x8C07E710
AIM_ANGLE, ANGLE_DIFF = 0x8C094550, 0x8C088B00
SIGS = {
    'task_create': 'ppii>p', 'spiral_make': 'ipii', 'lbeam_make': 'fiiiiiii', 'snd_midi_play': 'pi>i',
    'snd_shot_play': 'pi>i', 'snd_shot_fade': 'ii', 'snd_midi_playing': 'ii>i', 'aim_angle': 'ip>i',
    'angle_diff': 'ii>i', 'task_end': 'p', 'model_nodes_open': 'i>p',
}
_CALLS = [0]
BLK = 0x184                     # the block at the shot's +0x184 (shot_model_make's extra)
SIZE = BLK + 0x28


def _next():
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _shot(t, state, frame, phase, shot, curve, vang, life, pos_x, vel_x, pos_y=0.0, spec=None, hit=0):
    """a shot's work (its block at +0x184, the spec at +0x80) with the fields set; returns the work's address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(SIZE + 0x18))
    o = 0x18
    struct.pack_into('<3f', b, o + 4, pos_x, pos_y, t.rng.uniform(-30, 30))
    struct.pack_into('<3f', b, o + 0x10, vel_x, t.rng.choice((0.0, 0.1, -0.2, 0.3)), t.rng.uniform(-0.2, 0.2))
    struct.pack_into('<i', b, o + 0x20, t.rng.randint(-0x8000, 0x7FFF))
    b[o + 0x2A] = hit
    b[o + 0x68] = shot & 0xFF
    b[o + 0x69] = t.rng.choice((-1, 0, 2)) & 0xFF
    b[o + 0x6B] = phase
    b[o + 0x6D] = t.rng.getrandbits(8)
    base = t.bytes(bytes(b))
    w = base + o
    k = BLK + o
    struct.pack_into('<B', t.mem, base - ARENA + k, state)
    struct.pack_into('<H', t.mem, base - ARENA + k + 2, frame)
    struct.pack_into('<i', t.mem, base - ARENA + k + 4, vang)
    struct.pack_into('<i', t.mem, base - ARENA + k + 8, curve)
    struct.pack_into('<H', t.mem, base - ARENA + k + 0xC, life)
    struct.pack_into('<3f', t.mem, base - ARENA + k + 0x10, *[t.rng.uniform(-20, 20) for _ in range(3)])
    struct.pack_into('<3f', t.mem, base - ARENA + k + 0x1C, *[t.rng.uniform(-20, 20) for _ in range(3)])
    if spec is None:
        sb = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
        struct.pack_into('<f', sb, 0, t.rng.uniform(-30, 30))       # the spec's x and z: the curve's ends
        struct.pack_into('<f', sb, 8, t.rng.uniform(-30, 30))
        spec = bytes(sb)
    spec_addr = t.bytes(spec)
    struct.pack_into('<I', t.mem, base - ARENA + o + 0x180, base + k)   # its block: the +0x184 of the work
    struct.pack_into('<I', t.mem, base - ARENA + o + 0x80, spec_addr)
    return w


# (state, frame, phase, shot port, curve, vang, life, pos.x, vel.x)
UPDATE_CASES = [
    (0, 50, 3, -1, 0x1000, 0x10, 5, 2.0, 0.0), (0, 97, 0, -1, 0x1000, 0x10, 5, 2.0, 0.0),
    (1, 0x9C, 0, -1, 0x1000, 0x10, 5, 2.0, 0.0), (1, 10, 2, 3, 0x1000, 0x10, 5, 2.0, 0.0),
    (1, 10, 2, -1, 0x1000, 0x10, 5, 2.0, 0.0), (1, 10, 0, -1, 0x8000, 0x10, 5, 2.0, 0.0),
    (2, 10, 0, -1, 0x7000, 0x10, 5, 2.0, 0.0), (2, 10, 0, -1, 0x8000, 0x10, 5, 2.0, 0.0),
    (2, 10, 1, -1, 0x7000, 0x2F, 10, 2.0, 0.0), (2, 10, 1, -1, 0x7000, -0x2F, 10, 2.0, 0.0),
    (2, 10, 1, -1, 0x7000, 0x0, 0x6A5, 2.0, 0.0), (2, 10, 1, -1, 0x7000, -0x30, 10, 2.0, 0.0),
    (2, 10, 1, -1, 0x7000, 0x30, 10, 2.0, 0.0), (2, 10, 2, -1, 0x7000, 0x0, 5, 50.0, 0.0),
    (2, 10, 2, -1, 0x7000, 0x0, 5, -50.0, 0.0), (2, 10, 2, -1, 0x7000, 0x0, 5, 10.0, 0.1),
    (2, 10, 2, -1, 0x7000, 0x0, 5, 10.0, 0.3), (2, 10, 2, -1, 0x7000, 0x0, 5, -10.0, -0.1),
    (2, 10, 2, -1, 0x7000, 0x0, 5, -10.0, -0.3), (2, 10, 2, -1, 0x7000, 0x0, 5, 0.0, 0.0),
    (2, 10, 2, -1, 0x7000, 0x0, 5, 45.0, 0.0), (2, 10, 2, -1, 0x7000, 0x0, 5, -45.0, 0.0),
    (0, 97, 1, 2, 0x1000, 0x0, 5, 2.0, 0.0), (0, 96, 1, -1, 0x1000, 0x0, 5, 2.0, 0.0),
    (1, 0x9C, 1, 2, 0x1000, 0x0, 5, 2.0, 0.0),
]


def boss2_shot_update(t):
    t.ret = 'r0'
    k = _next() - 1
    st, frame, phase, port, curve, vang, life, px, vx = UPDATE_CASES[k]
    c = _Calls(t)
    c.replace(LBEAM_MAKE, 'fiiiiiii')
    c.replace(SND_MIDI_PLAY, 'pi>i', ret=t.rng.randint(0, 3))
    c.replace(SND_SHOT_PLAY, 'pi>i', ret=t.rng.randint(0, 3))
    c.replace(SND_SHOT_FADE, 'ii')
    c.replace(SND_MIDI_PLAYING, 'ii>i', ret=t.rng.randint(0, 3))
    c.replace(AIM_ANGLE, 'ip>i', ret=t.rng.randint(0, 0x7F))
    c.replace(ANGLE_DIFF, 'ii>i', ret=t.rng.choice((0, 5, 9)))
    hit = (t.rng.getrandbits(8) & 0xFE) | (1 if k == 22 else 0)
    return [_shot(t, st, frame, phase, port, curve, vang, life, px, vx, hit=hit)]


def boss2_shot_make(t):
    t.ret = 'r0'
    k = _next() - 1
    arm = t.buf(0x18 + SIZE) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    c.replace(SPIRAL_MAKE, 'ipii')
    c.replace(MODEL_NODES_OPEN, 'i', ret=0x40)                       # the shot's model nodes (a made-up pointer)
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', spec, 0, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<3f', spec, 0x18, *[t.rng.uniform(-30, 30) for _ in range(3)])
    spec[0x38] = t.rng.choice((0, 1, 0x80, 0))
    time = t.rng.choice((0, 5, 0x6A5, 0x7FFF, 0x100))
    return [t.bytes(bytes(spec)), time]

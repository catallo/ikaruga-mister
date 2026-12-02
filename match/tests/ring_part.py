"""tests for match/src/ring_part.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

SIGS = {
    'orbit_make': 'cpi', 'orbit_ring_create': 'b64>p', 'memset': 'pii>p',
    'njCos': 'i>f', 'rand16': '>i', 'task_end': 'p', 'lbeam_make_full': 'cpppp', 'snd_midi_play': 'pi>i',
    'snd_shot_play': 'pi>i', 'snd_shot_fade': 'ii', 'snd_midi_playing': 'ii>i',
}
STAGE_POS = 0x8C1E7D64
UNREACHED = {'ring_part_burst': 'the switch is on a byte the game zero-extends, so its test for a negative state (8C096480-8C096486) never holds; '
             "and the unsigned fix-up of the beam's step count (8C096812-8C096816, adds 2^32 when the float is negative) never runs, "
             'since a count shifted right by 2 is never negative'}
PIECE_SPAWN, WISP_AIM_B, BOLT_AIM_B, SND_SHOT_PLAY, SND_MIDI_PLAY = 0x8C08C4F4, 0x8C091764, 0x8C0913E4, 0x8C07E1B0, 0x8C07DD44
SND_SHOT_FADE, SND_MIDI_PLAYING, CALC_POINT, TASK_END = 0x8C07E3B4, 0x8C07E710, 0x8C03C5E4, 0x8C079474


def _obj(t, state, timer, turn, step, speed, kind, done=0, posx=None, climb=None):
    """the ring object's work (0x1C8 bytes) with its task header before it: returns the work"""
    b = bytearray(t.rng.randrange(256) for _ in range(0x1C8))
    ring = t.floats(3, -40.0, 40.0)
    struct.pack_into('<B3x', b, 0, done)
    if posx is None:
        posx = t.rng.uniform(-30, 30)
    struct.pack_into('<3f', b, 4, posx, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))
    struct.pack_into('<2i', b, 0x20, t.u32(0, 0xFFFF), t.u32(0, 0xFFFF))
    b[0x2A] = kind
    b[0x69] = state
    b[0x6A] = t.u32(0, 255)
    struct.pack_into('<I3i', b, 0x70, timer, turn, speed, step)
    struct.pack_into('<3f', b, 0x98, *(t.rng.uniform(-40, 40) for _ in range(3)))
    b[0xB9] = t.u32(0, 255)
    struct.pack_into('<I', b, 0xC0, ring)
    struct.pack_into('<f', b, 0x1AC, t.rng.uniform(0, 0.3) if climb is None else climb)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _fakes(t):
    """the callees the burst makes, as recorders (sounds give a port, or -1)"""
    c = _Calls(t)
    c.replace(PIECE_SPAWN, 'ippff', tag=1)
    c.replace(WISP_AIM_B, 'fipi', tag=2)
    c.replace(BOLT_AIM_B, 'fipi', tag=3)
    c.replace(SND_SHOT_PLAY, 'pi', ret=t.rng.choice((0xFFFFFFFF, 0, 5)), tag=4)
    c.replace(CALC_POINT, 'p-', tag=9)
    c.replace(TASK_END, 'p', tag=10)


_calls = [0, 0]
# (state, timer, turn (None: the step less than the boundary), speed, kind, stage_pos, done, pos x, climb), cycled
BURST = [
    (0, 0, 5, 0, 0, 3000.0, 0, None, None), (1, 0, 0x4000, 0, 1, 3000.0, 0, None, None),
    (1, 0, 0x4001, 0x1F, 0, 3000.0, 0, None, None), (1, 0, 0x6000, 0x20, 1, 3000.0, 0, None, None),
    (1, 0, 0x8000, 0, 0, 3000.0, 0, None, None), (1, 0, 0x8001, 0, 1, 3000.0, 0, None, None),
    (2, 0, 0, 0x1F, 0, 3000.0, 0, None, None), (2, 0x40, 0, 0x20, 1, 3000.0, 0, None, None),
    (2, 0x41, 0, 5, 0, 3000.0, 0, None, None), (3, 0, 0, 5, 0, 3000.0, 0, None, None),
    (3, 0x40, 0, 5, 1, 3000.0, 0, None, None), (3, 0x41, 0, 0, 0, 3000.0, 0, None, None),
    (3, 0x41, 0, 5, 1, 3000.0, 0, None, None), (3, 0x20, 0, 5, 0, 3000.0, 0, None, None),
    (3, 0x9F, 0, 5, 1, 3000.0, 0, None, None), (3, 0xA0, 0, 5, 0, 3000.0, 0, 7.5, None),
    (3, 0xA1, 0, 5, 1, 3000.0, 0, None, None), (3, 0xA4, 0, 5, 1, 3000.0, 0, 0.0, None),
    (3, 0xBC, 0, 5, 0, 3000.0, 0, -3.0, None), (3, 0xC0, 0, 5, 1, 2000.5, 0, None, None),
    (3, 0xC1, 0, 5, 0, 2000.0, 0, None, None), (4, 0, 0, 5, 0, 3000.0, 0, 7.5, 0.1),
    (4, 0, 0, 5, 1, 3000.0, 0, 0.0, 0.25), (4, 0, 0, 5, 0, 3000.0, 1, None, None),
    (5, 0, 0, 5, 1, 3000.0, 0, None, None),
]


def ring_part_burst(t):
    _fakes(t)
    t.ret = None
    n = _calls[0] % len(BURST)
    _calls[0] += 1
    state, timer, turn, speed, kind, stage, done, posx, climb = BURST[n]
    step = 0x60 if t.u32(0, 1) else 0x120
    if state == 1:
        turn = turn - step if turn else 0
        if n == 4:                                  # the end of the turn's first part and the boundary 0x8000
            turn = 0x8000 - step
        if n == 5:
            turn = 0x8001 - step
    if state == 0:
        turn = t.u32(0, 0x8200)
    t.pokef(STAGE_POS, stage)
    return [_obj(t, state, timer, turn, step, speed, kind, done, posx, climb)]


BEAM = [
    (0, 0, 0, 0, 0), (1, 0, 0x4C00 - 0x120, 0x20, 0), (1, 0, 0x4C01 - 0x120, 0x20, 1), (1, 0, 0x2000, 0, 0),
    (1, 0, 0x8000 - 0x120, 5, 1), (1, 0, 0x8001 - 0x120, 5, 0), (1, 0, 0x8001 - 0x120, 5, 1),
    (2, 0, 0, 0x76, 0), (2, 0, 0, 0x77, 0), (2, 0, 0, 0x78, 0), (2, 59, 0, 5, 0), (2, 60, 0, 5, 0),
    (2, 61, 0, 5, 0), (2, 0x100, 0, 5, 0), (2, 0x101, 0, 5, 0), (2, 0x101, 0, 5, 0), (2, 0x102, 0, 5, 0),
    (3, 0, 0, 5, 0), (3, 0, 0, 5, 0), (3, 0, 0, 5, 0), (3, 0, 0, 5, 0), (4, 0, 0, 5, 0), (3, 0, 0, 5, 0),
    (1, 0, 0x6000, 5, 1), (2, 0x101, 0, 5, 1),
]


def ring_part_beam(t):
    t.shallow = True
    t.ret = None
    n = _calls[1] % len(BEAM)
    _calls[1] += 1
    state, timer, turn, speed, kind = BEAM[n]
    if state == 3:
        done, climb = (1, None) if n in (17, 22) else (0, (0.1, 0.25, 0.0)[n - 18] if n < 21 else 0.2)
    else:
        done, climb = 0, None
    o = _obj(t, state, timer, turn, 0x120, speed, kind, done, None, climb)
    port = 0xFF if n in (13, 14, 16, 24) else t.rng.choice((0, 3, 0x80))
    if n == 15:
        port = 3
    t.mem[o - ARENA + 0x6D] = port
    return [o]


def ring_part_init(t):
    t.shallow = True                                  # orbit_make: noted (its kind is a byte: 'c')
    t.ret = None
    obj = t.buf(0x200)
    o = obj - ARENA
    t.mem[o + 0x68] = 0x55
    t.mem[o + 0xB8] = t.u32(0, 255)
    t.mem[o + 0xBA] = t.u32(0, 255)
    t.mem[o + 0x6C] = t.u32(0, 1) * 7
    return [obj]


def ring_part_start(t):
    t.shallow = True
    t.ret = None
    obj = t.buf(0x200)
    return [obj]

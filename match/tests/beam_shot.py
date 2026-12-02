"""tests for match/src/beam_shot.c (tools/difftest.py; match/GUIDE.md says how they are written). The shot maker
(shot_model_make) and the stage's sound and fade (FUN_8c0a9354) are replaced by recorders (model.py's _Calls)."""
import struct

from model import _Calls

SHOT_MODEL_MAKE, STAGE_SOUND = 0x8C0A98F4, 0x8C0A9354

UNREACHED = {}


def beam_shot_make(t):
    c = _Calls(t)
    rng = t.rng
    spec = bytearray(rng.getrandbits(8) for _ in range(0x40))
    spec[0x39] = rng.choice((0, 1, 0, 1, 2, rng.getrandbits(8)))
    block = t.buf(0x10)                                 # the shot's extra block, junk: the maker zeroes its parts
    w = bytearray(rng.getrandbits(8) for _ in range(0x200))
    struct.pack_into('<I', w, 0x180, block)
    work = t.bytes(bytes(w)) if t.u32(0, 3) else 0     # three calls in four there is room
    c.replace(SHOT_MODEL_MAKE, 'pi', work)
    c.replace(STAGE_SOUND, 'iiif')
    t.ret = 'r0'
    return [t.bytes(bytes(spec))]


LBEAM_MAKE_FULL, SND_MIDI_PLAY, SND_SHOT_PLAY = 0x8C093B60, 0x8C07DD44, 0x8C07E1B0
SND_SHOT_FADE, SND_MIDI_PLAYING = 0x8C07E3B4, 0x8C07E710
_UPD = [0]
# p0 (phase), counter, limit, shot's port, state (+0x6B), w0, speed (+0x18), what snd_shot_play returns
_CASES = [
    (0, 50, 300, 3, 0, 0, 0.0, 0),        # phase 0, quiet
    (0, 150, 300, 3, 0, 0, 0.0, 0),       # phase 0: the beam is made
    (1, 0xA0, 10, 3, 0, 0, 0.0, 2),       # phase 1: the one-shot starts, past the limit: fade, the port is 2
    (1, 0xA0, 10, 3, 0, 0, 0.0, 0xFF),    # the port is -1: no fade
    (1, 50, 100, 3, 0, 0, 0.0, 0),        # phase 1, not past the limit
    (1, 0x50, 0x20, 3, 0, 0, 0.0, 0),     # phase 1, past the limit, no one-shot
    (2, 50, 300, 3, 0, 0, 0.0, 0),        # phase 2: nothing
    (0, 50, 300, 3, 1, 1, 0.0, 0),        # state 1, first byte set: returns 1
    (0, 50, 300, 3, 1, 0, 0.05, 0),       # state 1: speed grows
    (0, 50, 300, 3, 1, 0, 0.5, 0),        # state 1: speed at its top
    (0, 50, 300, 3, 2, 0, 0.0, 0),        # state 2
    (0, 50, 10, 3, 0, 0, 0.0, 0),         # state 0 past the limit: state moves on
]


def beam_shot_update(t):
    """a beam shot's update, twelve cases in turn (see _CASES): the beam made, the one-shot and its fade, the state
    moves, the speed's growth and the return of 1; each callee is a recorder noting its arguments"""
    c = _Calls(t)
    rng = t.rng
    f = rng.uniform
    _UPD[0] += 1
    p0, counter, limit, port, st, w0, w18, play = _CASES[_UPD[0] % 12]
    c.replace(LBEAM_MAKE_FULL, 'ipppp', tag=1)
    c.replace(SND_MIDI_PLAY, 'pi', rng.choice((0, 1, 0x7F, 0xFF)), tag=2)
    c.replace(SND_SHOT_PLAY, 'pi', play, tag=3)
    c.replace(SND_SHOT_FADE, 'ii', 0, tag=4)
    c.replace(SND_MIDI_PLAYING, 'ii', rng.choice((0, 3, 0xFF)), tag=5)
    block = bytearray(rng.getrandbits(8) for _ in range(0x10))      # the extra block: phase, counter, limit
    block[0] = p0
    struct.pack_into('<HH', block, 2, counter, limit)
    w = bytearray(rng.getrandbits(8) for _ in range(0x200))
    w[0] = w0
    w[0x68] = port
    w[0x6B] = st
    w[0x2A] = (rng.getrandbits(8) & 0xFE) | ((_UPD[0] // 12) & 1)   # the side: kind 0x22 (first 12 calls) or 0x11
    struct.pack_into('<3f', w, 4, f(-40, 40), f(-40, 40), f(-40, 40))
    struct.pack_into('<3f', w, 0x10, f(-2, 2), f(-2, 2), w18)
    struct.pack_into('<I', w, 0x180, t.bytes(bytes(block)))
    t.ret = 'r0'
    return [t.bytes(bytes(w))]

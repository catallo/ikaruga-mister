"""tests for match/src/pod_fx.c (tools/difftest.py; match/GUIDE.md says how they are written). part_make and the sound
(snd_midi_play) are recorders: the part's spec and the sound's number and place are noted. task_create runs as the game's
(it makes the work and its header). pod_fx_end runs with its sound's port set to -1 or a port, and snd_shot_stop is shallow
(its port noted)."""
from model import _Calls

PART_MAKE = 0x8C093C3C
SND_MIDI_PLAY = 0x8C07DD44
SIGS = {'snd_shot_stop': 'c', 'part_make': 'ppipp', 'snd_midi_play': 'pi'}
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def pod_fx_make(t):
    _next()
    c = _Calls(t)
    c.replace(PART_MAKE, 'ppipp', ret=0, tag=1)
    c.replace(SND_MIDI_PLAY, 'pi', ret=0, tag=2)
    owner = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    t.poke8(owner + 0x39, t.u32(0, 255))
    t.ret = 'r0'
    return [owner]


def pod_fx_end(t):
    k = _next()
    t.shallow = True
    t.ret = None
    w = t.buf(0x104)
    t.poke8(w + 0x74, (-1, 0, 7)[k % 3] & 0xFF)
    return [w]

"""tests for match/src/slot_seq.c (tools/difftest.py; match/GUIDE.md says how they are written). A slot's sequence: its
work (0x1C bytes with its task header before it) and its object (the slots' places at +0x1B4). Deep, except the
sprite and sound calls, which are recorders (noted with their arguments; the sprite's scale is noted as its words)."""
import struct

from common import ARENA
from model import _Calls

CAM = 0x8C1E7E90
DAT_FLAG = 0x8C1E7D50
SPRITE_Z = 0x8C07B2C8
SOUND = 0x8C07E1B0
PUSH, POP, TRANSLATE = 0x8C05A460, 0x8C05A2DC, 0x8C05D18C


SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'sprite_draw_here_z': 'fiib8i', 'rand_f': '>f',
}


_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _cam(t):
    """the stage camera's work with its distance at +8 (poked into 8C1E7E90)"""
    c = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x20)))
    t.poke32(CAM, c)
    t.poke32(c + 8, t.rng.randint(-600, 600) & 0xFFFFFFFF)


def _obj(t):
    """an object with the slots' places (floats, 12 slots at +0x1B4) and random bytes around them"""
    o = bytearray(t.rng.getrandbits(8) for _ in range(0x1B4 + 12 * 12 + 16))
    struct.pack_into('<%df' % 36, o, 0x1B4, *[t.rng.uniform(-200, 200) for _ in range(36)])
    return t.bytes(bytes(o))


def _work(t, phase, count, scale, slot, mode, sprite):
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x1C))
    struct.pack_into('<I', w, 0, _obj(t))
    struct.pack_into('<i', w, 4, t.rng.randrange(0x10000))
    w[8] = slot
    w[9] = mode
    w[0xA] = phase
    struct.pack_into('<H', w, 0xC, count)
    struct.pack_into('<i', w, 0x10, sprite)
    struct.pack_into('<i', w, 0x14, t.rng.randrange(0x10000))
    struct.pack_into('<f', w, 0x18, scale)
    return t.bytes(bytes(0x18) + bytes(w)) + 0x18


def slot_seq_update(t):
    """a sequence's update at one of its phases: the stage flag's bit 1 set or not, the count at 16 or not, the scale
    over or under 0.5, slot 0 (the sound) or not"""
    _cam(t)
    calls = _Calls(t)
    calls.replace(SOUND, 'pi', 0)
    k = _next()
    t.poke8(DAT_FLAG, 2 if k % 5 == 3 else 0)
    phase = (0, 1, 2, 3)[k % 3 if k % 7 else 3]
    count = (15, 3, 16, 0)[k % 4] if k % 2 else 15
    scale = t.rng.uniform(-0.5, 2.0)
    slot = (0, 0, 3, 11)[k % 4]
    sprite = 0x10903 if phase == 0 else 0x10900
    t.ret = None
    return [_work(t, phase, count, scale, slot, (k & 3) * 3, sprite)]


def slot_seq_draw(t):
    """a sequence drawn: its sprite (id 0x10903 or 0x10900, the mode's kind) and the second one for 0x10903. The
    sprite calls are recorders (noted with their arguments, the scale's words too); the matrix and rand_f run"""
    _cam(t)
    calls = _Calls(t)
    calls.replace(SPRITE_Z, 'fii-i', 0, mem=[(2, 2, 0, 4)])
    calls.replace(PUSH, '', 0)
    calls.replace(POP, '', 0)
    calls.replace(TRANSLATE, 'ifff', 0)
    t.ret = None
    sprite = t.rng.choice((0x10903, 0x10900))
    return [_work(t, t.u32(0, 2), t.u32(0, 16), t.rng.uniform(-0.5, 2.0), t.u32(0, 11), t.u32(0, 255), sprite)]


def slot_seq_make(t):
    """a sequence made (deep: task_create runs as the game's, or gives 0 when there is no memory)"""
    t.ret = None
    return [_obj(t), t.u32(0, 11), t.u32(0, 255), t.u32(0, 0xFFFF)]

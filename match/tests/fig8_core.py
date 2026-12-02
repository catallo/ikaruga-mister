"""tests for match/src/fig8_core.c (tools/difftest.py; match/GUIDE.md says how they are written). fig8_core_make: its task
(task_create runs as the game's, so the allocation failing on the last calls gives the 'no task' path), obj_init as the
game's, and sfx_bank_load_q noted (a recorder: the sound bank is loaded from the disc). fig8_core_draw is shallow: its
matrix calls, its three models, its sprites and its hit list are noted; rand_f's value is the stub's. The camera's mode
(0, 1 or other), its distance and its unk_94 are poked."""
import struct

from common import ARENA
from model import _Calls

CAM = 0x8C1E7E90
SFX_BANK_LOAD_Q = 0x8C07D8F0
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njTranslateEx': 'p',
        'njRotateX': 'ii', 'njRotateY': 'ii', 'njRotateZ': 'ii', 'njGetMatrix': 'p', 'model_draw_motion': 'fiii',
        'sprite_draw_here_z': 'fiipi', 'hit_list_add': 'ip', 'rand_f': '>f'}

_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25


def fig8_core_make(t):
    """the core's make: its task (header and work), its state, its models' frames, its hit object (obj_init, kind |= 2),
    the hit on; the sound bank noted, the flags set (none when the task cannot be made)"""
    t.ret = None
    _Calls(t).replace(SFX_BANK_LOAD_Q, 'pi', tag=1)
    return []


def fig8_core_draw(t):
    """the core's draw, shallow: the camera's mode 0 (the view's matrix and the controller's place), mode 1 (its own place,
    its hit listed), or another mode (only its models and glow); its matrix saved or kept; its glow sprites"""
    t.shallow = True
    t.ret = None
    r = t.rng
    k = _next()
    mode = (0, 1, 0, 2, 1)[k % 5]
    cam = t.bytes(bytes(0xA0))
    o = cam - ARENA
    struct.pack_into('<B', t.mem, o, mode)
    struct.pack_into('<i', t.mem, o + 8, r.randint(-500, 500))
    struct.pack_into('<f', t.mem, o + 0x94, r.uniform(-300, 300))
    t.poke32(CAM, cam)
    w = bytearray(r.getrandbits(8) for _ in range(0x168))
    struct.pack_into('<3f', w, 0x68, r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-30, 30))
    struct.pack_into('<3i', w, 0x74, r.randrange(0x10000), r.randrange(0x10000), r.randrange(0x10000))
    struct.pack_into('<3f', w, 0xE8, r.uniform(0, 5), r.uniform(0, 5), r.uniform(0, 5))
    w[0x07] = 1 if k % 3 else 0
    w[0x08] = r.randrange(256)
    struct.pack_into('<i', w, 0x0C, 0x11000 + (k & 0xFF))
    struct.pack_into('<f', w, 0x10, r.uniform(0.5, 3))
    w[0x14] = 1 if k % 4 == 3 else 0
    struct.pack_into('<f', w, 0x20, r.choice((0.0, 1.5, -1.0)))
    w[0x84] = 1 if k % 6 == 5 else 0
    w[0x85] = 1 if k % 2 else 0
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]

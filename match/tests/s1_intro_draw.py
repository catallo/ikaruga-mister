"""tests for match/src/s1_intro_draw.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CAM, G_FRAME_RUN = 0x8C1E7E90, 0x8C174E04
TASK_CREATE, NJ_PUSH, NJ_POP, NJ_GET = 0x8C079314, 0x8C05A460, 0x8C05A2DC, 0x8C05777C
SND_MIDI_PLAY, STAGE_END_SET = 0x8C07DD44, 0x8C09D4E8
SIGS = {
    'njTranslate': 'pfff', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'rand_f': '>f',
    'sprite_draw_3d': 'iipi>i', 'sprite_draw_here_z': 'fiipi', 'njGetMatrix': 'p', 'task_create': 'ppii>p',
    'path_open': 'p>p', 'path_eval': 'pfppp', 'path_free': 'p', 'cam_set_goal': 'p', 'stage_end_set': 'i',
    'intro_banner_create': '', 'snd_midi_play': 'pi>i', 'intro_update': 'p', 'intro_draw': 'p',
}


def _intro(t, flash_b=None, glow=None):
    """an IntroTask (0x148 bytes, its 0x18-byte header before it): the flash and glow fields made"""
    f = t.rng.uniform
    t.bytes(bytes(0x18))
    b = bytearray(0x148)
    struct.pack_into('<f', b, 0x6C, f(-3.0, 3.0))                                  # flash_a
    struct.pack_into('<f', b, 0x70, flash_b if flash_b is not None else t.rng.choice((-1.0, 0.0, 2.0, 3.0, 4.0, 5.0)))
    b[0x69] = t.u32(0, 255)                                                         # flash_alpha
    b[0xE8] = glow if glow is not None else t.u32(0, 1)                             # glow_on
    struct.pack_into('<f', b, 0xEC, f(0.0, 15.0))                                  # glow_dir
    return t.bytes(bytes(b))


def intro_draw(t):
    t.shallow = True
    t.ret = None
    t.poke32(G_FRAME_RUN, t.rng.randint(0, 5000))
    return [_intro(t)]


def intro_create(t):
    t.ret = None
    cam = t.bytes(bytes(0x20))
    t.poke32(CAM, cam)
    c = _Calls(t)
    c.replace(NJ_PUSH, '', 0, 1)
    c.replace(NJ_POP, '', 0, 2)
    c.replace(NJ_GET, 'p', 0, 3)
    c.replace(SND_MIDI_PLAY, 'pi>i', 0, 4)
    c.replace(STAGE_END_SET, 'i', 0, 6)
    # task_create: a made work (its header before it) on some calls, none (0) on others; its header is 0x18 bytes
    if t.u32(0, 3) == 0:
        ret = 0
    else:
        t.bytes(bytes(0x18))
        ret = t.bytes(bytes(0x148))
    c.replace(TASK_CREATE, 'ppii>p', ret, 5)
    return []

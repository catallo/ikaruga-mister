"""tests for match/src/grow_bolt_step.c (tools/difftest.py; match/GUIDE.md says how they are written). A grow bolt's work
is 0x74 bytes with its task header before it; its hit object is at +0x20. The update runs as the game's own, with the
ends (task_end), the puff, the debris, and the area probe as recorders (_Calls). The draw is shallow: its matrix, sprite
and hit list are noted with their arguments."""
import struct

from model import _Calls

CAM = 0x8C1E7E90
STAGE_STATE = 0x8C1E7D24          # stage_state_q: byte 0x2C is read
FRAME_RUN = 0x8C174E04            # g_frame_run
TASK_END, ABSORB_PUFF, AREA_PROBE, DEBRIS_BURST = 0x8C079474, 0x8C090BD8, 0x8C08B1E4, 0x8C09093C

SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateZ': 'pi',
        'sprite_draw_here_z': 'fiipi', 'hit_list_add': 'ip'}


def _bolt(t, w):
    hdr = bytes(0x18)
    return t.bytes(hdr + bytes(w)) + 0x18


def _fields(t):
    r = t.rng
    w = bytearray(r.getrandbits(8) for _ in range(0x74))
    struct.pack_into('<2f', w, 0, r.uniform(-45, 45), r.uniform(-45, 45))
    struct.pack_into('<f', w, 0x1C, r.uniform(0, 10))
    struct.pack_into('<3f', w, 0x10, r.uniform(-2, 2), r.uniform(-2, 2), 0.0)
    struct.pack_into('<H', w, 0x28, r.choice((0, 1, 1, 1)))     # the hit points
    w[0x22] = r.choice((0x00, 0x01, 0x02, 0x03, 0x35, 0x36))  # the team (its side bit)
    w[0x23] = r.choice((0, 0, 0, 1))                           # the hit object's flag
    w[0x2C] = 0
    struct.pack_into('<H', w, 0x62, r.choice((1, 2, 3, 4, 5)))
    struct.pack_into('<H', w, 0x64, r.choice((0, 1, 2)))
    w[0x60] = r.randrange(8)
    w[0x61] = r.choice((0x20, 0xFF, 30, 16, 0x40, 15, 3, 0))
    struct.pack_into('<i', w, 0x68, r.getrandbits(16))
    struct.pack_into('<I', w, 0x6C, r.choice((0x20800000, 0x20A00000)))
    return w


def grow_bolt_update(t):
    """the update: the field's edges, the hit points, the area and the stage's stop, the frame, the size, the fade"""
    t.ret = None
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(ABSORB_PUFF, 'pi')
    c.replace(DEBRIS_BURST, 'p')
    c.replace(AREA_PROBE, 'p', ret=t.rng.choice((0, 0, 0, 1)))
    t.poke8(STAGE_STATE + 0x2C, t.rng.choice((0, 0, 0, 2)))
    t.poke32(FRAME_RUN, t.rng.choice((0, 1, 2, 3)))
    return [_bolt(t, _fields(t))]


def grow_bolt_draw(t):
    """the draw: its matrix, its sprite (with the alpha in the draw colour) and its hit, once the alpha is full"""
    t.shallow = True
    t.ret = None
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    return [_bolt(t, _fields(t))]

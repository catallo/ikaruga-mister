"""tests for match/src/mode_sel.c (tools/difftest.py; match/GUIDE.md says how they are written). The mode select's work
(0x24 bytes, its header before it) is built with its cursor; the pads are Pad blobs (0x34 bytes, pressed at +0x10)
where pad1_q points. The sounds, the banks, the camera, the fades and the task's maker are recorders or shallow calls:
they are noted with their arguments and return what the test chooses."""
import struct

from common import ARENA
from model import _Calls

PADS = 0x8C174D70                   # pad1_q: two Pad pointers
BACKUP_13 = 0x8C1E4057              # the backup's byte 0x13
TASK_CREATE, SND_MIDI_PLAY = 0x8C079314, 0x8C07DD44
GLOBAL_14, GLOBAL_18 = 0x8C174E14, 0x8C174E18

SIGS = {
    'sfx_bank_load_q': 'pi>i', 'mode_sel_bank': 'i', 'stage_cam_create_q': 'i', 'FUN_8c0d081c': '',
    'fade_set': 'iiii', 'fade_start': 'iiiii>p', 'snd_midi_play_wait': 'ii>i', 'snd_midi_play': 'pi>i',
    'bank_load_ex': 'ipip>i',
}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is, counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _work(t, cursor):
    """the mode select's work (0x24 bytes, the header before it): the cursor (+0x16), the timer and the arrows junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x24))
    struct.pack_into('<H', b, 0x16, cursor)
    return t.bytes(bytes(b))


def _pads(t, pressed0, pressed1):
    """the two pads (0x34 bytes each), pressed (+0x10) as given, where pad1_q points"""
    for i, v in enumerate((pressed0, pressed1)):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, v)
        t.poke32(PADS + 4 * i, a)


# -- mode_sel_bank ---------------------------------------------------------------------------------------------------
def mode_sel_bank(t):
    """the bank's load with the async flag as given (the bank's name and table are the game's)"""
    t.shallow = True
    t.ret = None
    return [t.u32(0, 1)]


# -- mode_sel_pick ---------------------------------------------------------------------------------------------------
def mode_sel_pick(t):
    """the cursor at each option (0 to 2) and the globals: the byte goes to both, the sound 0x106 plays"""
    n = _next('mode_sel_pick')
    t.shallow = True
    t.poke8(GLOBAL_14, t.rng.getrandbits(8))
    t.poke8(GLOBAL_18, t.rng.getrandbits(8))
    t.ret = None
    return [_work(t, n % 3 if n < 20 else t.rng.randint(0, 0xFFFF))]


# -- mode_sel_cursor -------------------------------------------------------------------------------------------------
def mode_sel_cursor(t):
    """the cursor at 0, 1 or 2 and the pad (0 or 1) pressing back (0x10), forward (0x20), both, or neither: the back at
    0 and the forward at 2 do nothing; otherwise the cursor moves, its timer and arrow are set, the option's sound plays"""
    n = _next('mode_sel_cursor')
    t.shallow = True
    presses = (0x10, 0x20, 0x30, 0x00, 0x40)
    cursor = (0, 1, 2)[n % 3]
    pad = (n // 3) % 2
    pressed = [presses[(n // 6 + k) % len(presses)] for k in range(2)]
    _pads(t, pressed[0], pressed[1])
    t.ret = None
    return [_work(t, cursor), pad]


# -- mode05_modesel --------------------------------------------------------------------------------------------------
def mode05_modesel(t):
    """the scene starts: the task made (or not, for one call in five: no work to set) with the backup's byte 3 or not,
    the fade and the sounds noted; the banks and the camera are noted, not run"""
    n = _next('mode05_modesel')
    t.shallow = True
    t.poke8(BACKUP_13, (3, 0, 1)[n % 3])
    c = _Calls(t)
    buf = t.buf(0x24)
    c.replace(SND_MIDI_PLAY, 'pi', tag=2)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    t.ret = 0
    return []

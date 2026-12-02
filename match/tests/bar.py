"""tests for match/src/bar.c (tools/difftest.py; match/GUIDE.md says how they are written). A bar's work is built here
(its task header before it, the dying byte at +1 of it). bar_update runs deep; the parts it makes (bar_part_make) are a
recorder that notes the spec's set fields and the bar. bar_part_make runs deep over a made part (part_c_make is a
recorder that answers the made work, or 0), and bar_part_update runs deep with its area probe, its burst and its sound
as recorders (the probe answers 0 or 1 by the call)."""
import struct

from model import _Calls
from common import ARENA

BAR_PART_MAKE = 0x8C0B21EC
PART_C_MAKE = 0x8C094414
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
AREA_PROBE = 0x8C08B1E4
KILL_BURST = 0x8C090394
SND_SHOT_PLAY = 0x8C07E1B0
SETTING = 0x8C174E18
SIGS = {'task_end': 'p', 'part_c_make': 'pi', 'area_probe': 'p>i', 'kill_burst': 'fippi', 'snd_shot_play': 'pi>i'}
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _bar(t, dying=0, **f):
    """a bar's work: its task header (dying at +1) and 0x58 bytes, the fields by name (offset, format, values)"""
    offs = {'top': (0x00, '5f'), 'bot': (0x14, '5f'), 'top_ext': (0x28, '5f'), 'bot_ext': (0x3C, '5f'),
            'state': (0x50, 'B'), 'flip': (0x51, 'B'), 'wait': (0x52, 'h'), 'time': (0x54, 'H')}
    hdr = bytearray(0x18)
    hdr[1] = dying
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x58))
    for name, v in f.items():
        off, fmt = offs[name]
        struct.pack_into('<' + fmt, w, off, *(v if isinstance(v, (list, tuple)) else (v,)))
    a = t.bytes(bytes(hdr))
    t.bytes(bytes(w))
    return a + 0x18


def _spec(t, slot, side):
    """a part's spec (0x3A bytes read): its place, its speed up, its side and slot"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x3A))
    struct.pack_into('<3f', b, 0, t.rng.uniform(-9, 9), t.rng.uniform(-45, 45), 0.0)
    struct.pack_into('<f', b, 0x18, t.rng.choice((0.25, -0.25)))
    b[0x38] = side
    b[0x39] = slot
    return t.bytes(bytes(b))


def _made_part(t):
    """a made family C part: its header, 0x78 bytes, and its room (8 bytes) with the room's pointer in its +0x74"""
    hdr = bytearray(0x18)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x78 + 8))
    a = t.bytes(bytes(hdr) + bytes(w)) + 0x18
    struct.pack_into('<I', t.mem, a - ARENA + 0x74, a + 0x78)
    return a


# -- bar_part_make ----------------------------------------------------------------------------------------------
def bar_part_make(t):
    k = _next()
    c = _Calls(t)
    made = _made_part(t) if k % 2 else 0
    c.replace(PART_C_MAKE, 'pi', made, tag=1, mem=[(0, 7, 0, 4), (0, 2, 0x38, 1, 'b')])
    t.ret = 'r0'
    return [_spec(t, t.rng.randint(0, 4), t.rng.choice((0, 1))), _bar(t)]


# -- bar_update -------------------------------------------------------------------------------------------------
def bar_update(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(BAR_PART_MAKE, '-p', 0, tag=2, mem=[(0, 7, 0, 4), (0, 2, 0x38, 1, 'b')])
    c.replace(TASK_END, 'p', 0, tag=3)
    t.poke8(SETTING, k % 2)
    st = (0, 1, 1, 1, 2, 2, 3, 1, 1)[k % 9]
    if st == 1:
        time = t.rng.choice((0x10, 0x33F, 0x340, 0x341, 0x1000))
    elif st == 2:
        time = t.rng.choice((0x100, 0x190, 0x191, 0x1000))
    else:
        time = t.rng.choice((0x10, 0x800))
    f = dict(state=st, flip=t.rng.randint(0, 255), wait=t.rng.choice((0, 0, 3)), time=time,
             top=[t.rng.uniform(-60, 60) for _ in range(5)], bot=[t.rng.uniform(-60, 60) for _ in range(5)])
    return [_bar(t, dying=0, **f)]


# -- bar_part_update --------------------------------------------------------------------------------------------
def bar_part_update(t):
    k = _next()
    t.ret = 'r0'                               # 1 when it ends (a hit or its bar's end), 0 to go on
    c = _Calls(t)
    c.replace(AREA_PROBE, 'p>i', k % 2, tag=1)
    c.replace(KILL_BURST, 'fippi', 0, tag=2)
    c.replace(SND_SHOT_PLAY, 'pi>i', 0, tag=3)
    slot = (k // 3) % 5
    up = (k // 6) % 2 == 1                     # going up (vel.y above 0) or down
    m = k % 3                                  # 0: the slot's point is set; 1: it is not; 2: the part hits its edge
    top = [t.rng.uniform(-60, 60) for _ in range(5)]
    bot = [t.rng.uniform(-60, 60) for _ in range(5)]
    top_ext = [t.rng.uniform(-60, 60) for _ in range(5)]
    bot_ext = [t.rng.uniform(-60, 60) for _ in range(5)]
    eq = k % 4 == 0 and not up                 # going down, probe 0: its place lands exactly on the slot's edge
    y0 = round(t.rng.uniform(-40, 40) * 4) / 4  # a multiple of 0.25: y0 - 1 is exact in floats
    if up:
        top_ext[slot] = 100.0 if m < 2 else -100.0
        bot[slot] = -100.0 if m == 0 else 100.0
    else:
        bot_ext[slot] = y0 - 1.0 if eq else (-100.0 if m < 2 else 100.0)
        top[slot] = 100.0 if m == 0 else -100.0
    bar = _bar(t, dying=1 if k % 6 == 5 else 0, top=top, bot=bot, top_ext=top_ext, bot_ext=bot_ext)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x78 + 8))
    px, py = t.rng.uniform(-40, 40), (y0 if eq else t.rng.uniform(-40, 40))
    struct.pack_into('<3f', w, 4, px, py, 0.0)  # pos: x, y, z
    vy = -1.0 if eq else (t.rng.uniform(0.5, 2.0) if up else -t.rng.uniform(0.5, 2.0))
    struct.pack_into('<3f', w, 0x10, t.rng.uniform(-3, 3), vy, 0.0)
    w[0] = (0, 1)[k % 2]                                          # culled: not 0 now and then
    w[0x68] = (0, 1, 2)[k % 3]
    w[0x78:0x80] = bytes([slot, 0, 0, 0, 0, 0, 0, 0])             # the room: the slot, then the rest
    a = t.bytes(bytes(w))
    struct.pack_into('<I', t.mem, a - ARENA + 0x74, a + 0x78)
    struct.pack_into('<I', t.mem, a - ARENA + 0x78 + 4, bar)     # the room's bar
    return [a]


def bar_make(t):
    """a timed sequence's routine makes a bar: task_create (a recorder) answers a made work of 0x58 after its header,
    or 0 (the draw is the rts). The record's argument is not used; its return is not compared (the sequence ignores it)."""
    made = 0
    if t.u32(0, 1):
        made = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x58))) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=made, tag=4)
    t.ret = None
    return [t.u32(0, 0xFFFFFFFF)]

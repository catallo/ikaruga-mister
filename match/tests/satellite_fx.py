"""tests for match/src/satellite_fx.c (tools/difftest.py; match/GUIDE.md says how they are written). The satellite's
place (satellite_place) is the game's own, run deep. task_create, obj_make, task_end, stage_bar_set, kill_fx_b,
snd_midi_play, homer_create and wave_spawn are recorders: each notes its arguments and answers what the test chooses
(a made work or 0, a homing shot's work, nothing else)."""
import struct

from model import _Calls

_CALLS = [0]
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
STAGE_BAR_SET = 0x8C08FF98
KILL_FX_B = 0x8C090568
SND_MIDI_PLAY = 0x8C07DD44
HOMER_CREATE = 0x8C0926D4
WAVE_SPAWN = 0x8C08CC78
OBJ_MAKE = 0x8C08A3E8
STAGE_SETTING = 0x8C174E18


def satellite_make(t):
    c = _Calls(t)
    rng = t.rng
    made = t.buf(0x80) if t.u32(0, 3) else 0
    c.replace(TASK_CREATE, 'ppii', made)
    c.replace(OBJ_MAKE, 'ppiiipp', 0)
    # the parent: its angle, radius and place for satellite_place
    body = bytearray(rng.getrandbits(8) for _ in range(0x64))
    struct.pack_into('<I', body, 0x18, rng.getrandbits(32))
    struct.pack_into('<f', body, 0x20, rng.uniform(-60, 60))
    struct.pack_into('<3f', body, 0x40, rng.uniform(-200, 200), rng.uniform(-200, 200), rng.uniform(-200, 200))
    parent = t.bytes(bytes(body))
    t.ret = None
    return [parent, rng.getrandbits(8), rng.choice((0, 1))]


def satellite_update(t):
    c = _Calls(t)
    rng = t.rng
    f = rng.uniform
    _CALLS[0] += 1
    mode = _CALLS[0] % 5    # 0: the parent's dying (ends); 1: the stage event starts (bursts); 2: moves, fires;
                            # 3: moves, the parent does not fire; 4: moves, fires, the homing shots in turn
    t.poke8(STAGE_SETTING, rng.choice((0, 1, 2)))
    parent_dying = 1 if mode == 0 else 0
    pb = bytearray(rng.getrandbits(8) for _ in range(0x64))
    pb[0x11] = 0 if mode == 3 else 1
    pb[4] = rng.choice((0, 1, 2, 5))
    struct.pack_into('<H', pb, 0x30, rng.choice((0, 1, 59, 60)))
    struct.pack_into('<I', pb, 0x24, rng.getrandbits(16))
    struct.pack_into('<I', pb, 0x18, rng.getrandbits(32))
    struct.pack_into('<f', pb, 0x20, f(-60, 60))
    struct.pack_into('<3f', pb, 0x40, f(-200, 200), f(-200, 200), f(-200, 200))
    h = bytearray(rng.getrandbits(8) for _ in range(0x18))
    h[1] = parent_dying
    par = t.bytes(bytes(h) + bytes(pb)) + 0x18

    w = bytearray(rng.getrandbits(8) for _ in range(0x80))
    struct.pack_into('<I', w, 0, rng.getrandbits(32))
    struct.pack_into('<3f', w, 4, f(-40, 40), f(-40, 40), f(-40, 40))
    struct.pack_into('<3f', w, 0x10, f(-2, 2), f(-2, 2), f(-2, 2))
    w[0x2A] = rng.getrandbits(8)
    struct.pack_into('<H', w, 0x30, 0 if mode == 1 or mode == 0 else rng.choice((1, 30)))
    w[0x69] = rng.getrandbits(8)
    w[0x6A] = rng.choice((0, 1)) if mode == 4 else 0
    struct.pack_into('<H', w, 0x6C, rng.choice((0, 4, 8, 1, 2, 3, 5)) if mode in (2, 4) else rng.getrandbits(16))
    # the homing shots already made (their works, dying or not), or none
    for off in (0x70, 0x74):
        if mode == 4 and rng.random() < 0.5 or mode == 2 and rng.random() < 0.3:
            hw = bytearray(rng.getrandbits(8) for _ in range(0x18 + 0xB0))
            hw[1] = rng.choice((0, 1))
            struct.pack_into('<I', w, off, t.bytes(bytes(hw)) + 0x18)
        else:
            struct.pack_into('<I', w, off, 0)
    struct.pack_into('<I', w, 0x7C, par)
    c.replace(STAGE_BAR_SET, 'p', 0)
    c.replace(KILL_FX_B, 'ipppfi', 0)
    c.replace(SND_MIDI_PLAY, 'pi', 0)
    c.replace(TASK_END, 'p', 0)
    c.replace(WAVE_SPAWN, 'cppcfff', 0)
    c.replace(HOMER_CREATE, 'ffiiipip', t.buf(0xB0))
    t.ret = None
    return [t.bytes(bytes(w)) + 0]

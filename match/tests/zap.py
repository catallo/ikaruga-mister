"""tests for match/src/zap.c (tools/difftest.py; match/GUIDE.md says how they are written). A zap's work is built here
(its 0x18-byte task header before it, its fields packed in). The sound, motion and task calls are recorders (_Calls)
that note their arguments; the sine and cosine, and the sparks' maker in zap_make is a recorder too (zap_spark.py
tests it). The game's own routines run deep."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
MOTION_STEP = 0x8C07CC64
SND_MIDI_PLAY = 0x8C07DD44
SND_MIDI_VOL = 0x8C07DE7C
SND_SHOT_PLAY = 0x8C07E1B0
SPARK_MAKE = 0x8C0B09AC
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'motion_step': 'iiipf>i', 'snd_midi_play': 'pi>i',
        'snd_midi_vol': 'iii', 'snd_shot_play': 'pi>i', 'zap_spark_make': 'pf'}
UNREACHED = {'zap_make': 'the callers of the spec pass kind 0 or 1 only (8C0B0F00 and 8C0B1058, whose spec bytes '
                         '0x39 are the literal 0 and 1 they pass). Any other kind leaves fr14 and fr15 as the caller had '
                         'them, which is one bra (8C0B0EAC) the tests do not run'}
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _zap(tr, dying=0, **f):
    """a zap's work (0x4C bytes, its task header before it, dying at +1 of the header): the fields by name (offset,
    format, values); the rest junk. Returns the work's address"""
    offs = {'kind': (0x00, 'B'), 'mode': (0x01, 'B'), 'state': (0x02, 'B'), 'snd_a': (0x03, 'B'), 'snd_b': (0x04, 'B'),
            'snd_c': (0x05, 'B'), 'key': (0x08, 'f'), 'to1': (0x0C, 'f'), 'step1': (0x10, 'f'), 'to2': (0x14, 'f'),
            'step2': (0x18, 'f'), 't': (0x28, 'i'), 'step': (0x2C, 'i'), 'from': (0x30, 'f'), 'to': (0x34, 'f'),
            'pos': (0x38, '3f'), 'speed': (0x44, 'f'), 'frame': (0x48, 'f')}
    hdr = bytearray(0x18)
    hdr[1] = dying
    w = bytearray(tr.rng.getrandbits(8) for _ in range(0x4C))
    for name, v in f.items():
        off, fmt = offs[name]
        struct.pack_into('<' + fmt if fmt[0] != '3' else '<3f', w, off, *(v if isinstance(v, tuple) else (v,)))
    a = tr.bytes(bytes(hdr))
    tr.bytes(bytes(w))
    return a + 0x18


def _spec(t, kind, mode):
    """a zap's spec (0x40 bytes): x, y, z, the lerp numbers at 0x18 to 0x34, the kind, mode and sound flags at 0x39"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0, t.rng.uniform(-60, 60), t.rng.uniform(-60, 60), t.rng.uniform(-5, 5))
    struct.pack_into('<8f', b, 0x18, *(t.rng.uniform(-60, 60) for _ in range(8)))
    b[0x39] = kind
    b[0x3A] = mode
    b[0x3B] = t.rng.choice((0, 1))
    b[0x3C] = t.rng.choice((0, 1))
    b[0x3D] = t.rng.choice((0, 1))
    return t.bytes(bytes(b))


def _sounds(c):
    c.replace(SND_MIDI_PLAY, 'pi>i', 0, tag=1)
    c.replace(SND_MIDI_VOL, 'iii', 0, tag=2)
    c.replace(SND_SHOT_PLAY, 'pi>i', 0, tag=3)


# -- zap_step_1 -------------------------------------------------------------------------------------------------
# (t, step, snd_a, snd_c) cases for state 1: the sine ease, the fade at 0x2000, the shot sound at 0x3C00, the end
_S1 = ((0x0100, 0x0100, 0, 0), (0x1FF0, 0x0040, 0, 1), (0x2000, 0x0010, 1, 1), (0x3BF0, 0x0100, 1, 0),
       (0x3000, 0x4000, 1, 1), (0x3FFF, 0x0000, 0, 1), (0x0F00, 0x0000, 1, 0))


def zap_step_1(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    _sounds(c)
    state = k % 4                                              # 3: past the states, nothing runs
    key = t.rng.uniform(-40, 40)
    y = key + (-1.0 if k % 4 < 2 else 1.0)                     # below the key (the start) or above it
    f = dict(mode=1, state=state, snd_b=(k // 4) % 2, key=key, to1=t.rng.uniform(-60, 60),
             step1=t.rng.choice((0.0, 5.0, 40.0)), to2=t.rng.uniform(-60, 60), step2=1.0,
             t=t.rng.randint(0, 0x7000), step=t.rng.choice((0, 0x100, 0x200, 0x4000)),
             pos=(t.rng.uniform(-60, 60), y, t.rng.uniform(-5, 5)), speed=t.rng.choice((0.0, 3.0, -1.0, 8.0)),
             frame=t.rng.uniform(0, 4), snd_a=0, snd_c=0, **{'from': t.rng.uniform(-60, 60)},
             to=t.rng.uniform(-60, 60))
    if state == 1:
        tt, st, sa, sc = _S1[(k // 4) % len(_S1)]
        f.update(t=tt, step=st, snd_a=sa, snd_c=sc)
    return [_zap(t, **f)]


# -- zap_step_2 -------------------------------------------------------------------------------------------------
def zap_step_2(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    _sounds(c)
    state = k % 4
    f = dict(mode=2, state=state, key=t.rng.uniform(-40, 40), to1=t.rng.uniform(-60, 60),
             step1=t.rng.choice((0x100, 0x800, 0x2000)), to2=t.rng.uniform(-60, 60),
             step2=float(t.rng.choice((0x100, 0x800, 0x4000))), **{'from': t.rng.uniform(-60, 60)},
             to=t.rng.uniform(-60, 60), pos=(t.rng.uniform(-60, 60), 0.0, t.rng.uniform(-5, 5)),
             t=t.rng.choice((0, 0x1000, 0x7F00, 0x7FFF)), step=t.rng.choice((0x100, 0x2000, 0x7F00)))
    f['pos'] = (f['pos'][0], f['key'] + (-1.0 if k % 4 < 2 else 1.0), f['pos'][2])
    if state == 1:                                             # the cosine ease (t under 0x8000), or the lerp back;
        f['t'], f['step'] = ((0x1000, 0x100), (0x7F00, 0x2000), (0x7EFF, 0x100))[(k // 4) % 3]   # 0x7EFF: 0x7FFF
    if state == 2:                                             # t + step exactly 0x8000 on half of them
        f['step'] = 0x100
        f['t'] = 0x8000 - 0x100 if (k // 4) % 2 else 0x1000
    return [_zap(t, **f)]


# -- zap_step_3 -------------------------------------------------------------------------------------------------
def zap_step_3(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    _sounds(c)
    state = (0, 1, 2)[k % 3]
    step1 = t.rng.choice((0x100, 0x3000, 0x7000))
    exact = (k // 3) % 2                                       # t + step exactly 0x8000 on half of them
    f = dict(mode=3, state=state, key=float(0x8000 - step1) if exact else t.rng.uniform(-40, 40),
             to1=t.rng.uniform(-60, 60), step1=float(step1), **{'from': t.rng.uniform(-60, 60)},
             to=t.rng.uniform(-60, 60), t=t.rng.choice((0x1000, 0x7F00, 0x7FFF)),
             step=t.rng.choice((0x100, 0x2000, 0x7000)), pos=(t.rng.uniform(-60, 60), 0.0, 0.0))
    if exact and state == 1:
        f['t'] = 0x8000 - f['step']
    return [_zap(t, **f)]


# -- zap_update -------------------------------------------------------------------------------------------------
def zap_update(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    _sounds(c)
    c.replace(TASK_END, 'p')
    c.replace(MOTION_STEP, 'iiipf>i', 0)
    mode = k % 5                                              # 0: none, 4: past the modes
    y = -60.0 if k % 7 == 6 else (-40.0 if k % 7 == 5 else t.rng.uniform(-30, 30))   # below -40: the zap ends
    f = dict(mode=mode, state=t.rng.choice((0, 1, 2)), key=t.rng.uniform(-30, 30), to1=t.rng.uniform(-60, 60),
             step1=t.rng.choice((0.0, 0x100, 0x2000)), to2=t.rng.uniform(-60, 60), step2=t.rng.choice((0x100, 0x800)),
             t=t.rng.choice((0, 0x1000, 0x7F00)), step=t.rng.choice((0x100, 0x2000)),
             **{'from': t.rng.uniform(-60, 60)}, to=t.rng.uniform(-60, 60),
             pos=(t.rng.uniform(-60, 60), y, t.rng.uniform(-5, 5)), speed=t.rng.choice((0.0, 2.0)),
             frame=t.rng.uniform(0, 3), snd_c=1, snd_a=1, snd_b=1)
    z = _zap(t, **f)
    return [z]


# -- zap_make ---------------------------------------------------------------------------------------------------
def zap_make(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    work = t.buf(0x4C)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else work)
    c.replace(SPARK_MAKE, 'pf', tag=1)
    return [_spec(t, kind=k % 2, mode=k % 4)]

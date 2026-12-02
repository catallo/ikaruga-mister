"""tests for match/src/burst_wave.c (tools/difftest.py; match/GUIDE.md says how they are written). The shape matrix
thunks run as the game's (njGetMatrix is pure: it copies the matrix stack into the shape). wave_burst_make runs deep: its
wave, bullets and sparks make tasks from the game's own code, and the flag picks the place's y. bolt_ring_update runs deep
too, except the two calls that reach the sound driver and the ships: snd_midi_play and aim_angle are recorded, and
return what the test chooses. Its work is a task's work, with the task header before it."""
import struct

from common import ARENA
from model import _Calls

AIM_ANGLE = 0x8C094550
SND_MIDI_PLAY = 0x8C07DD44
RAND_SEED = 0x8C174E90                  # rand16's state: a new one each call, so the bursts differ
SPARK_CREATE = 0x8C08C0BC               # spark_create: polar_point needs the matrix, so it is recorded (as bullet.py)
POLAR_POINT = 0x8C0796E0                # polar_point (ikmath.c's): recorded, it fills in the point it is given
BOLT_AIM_A = 0x8C091394                 # bolt_aim_a (bolt.c's): recorded, its bolt's place and angle are noted
SIGS = {'aim_angle': 'ip>i', 'snd_midi_play': 'pi>i'}
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def shape_matrix_504(t):
    t.ret = None
    return [t.buf(0x700)]


def shape_matrix_544(t):
    t.ret = None
    return [t.buf(0x700)]


def shape_matrix_584(t):
    t.ret = None
    return [t.buf(0x700)]


def shape_matrix_5c4(t):
    t.ret = None
    return [t.buf(0x700)]


def wave_burst_make(t):
    """the place (x and y from the work's +0x14 and +0x18, z 20), the flag: y from the work (1) or 20 (0)"""
    k = _next()
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    calls = _Calls(t)
    calls.cell = t.words([t.buf(0x1000)])
    calls.replace(SPARK_CREATE, 'ii-iff', 0, 3, mem=[(2, 3, 0, 4)])
    t.ret = None
    p = t.buf(0x40)
    struct.pack_into('<2f', t.mem, p - ARENA + 0x14, t.rng.uniform(-80, 80), t.rng.uniform(-80, 80))
    return [p, k & 1]


def bolt_ring_update(t):
    """a bolt ring's work in each state: 0 (set up), 1 (the place moves; the phase near its end or not), 2 (the speed
    above or below the sine's point, the frame every fourth or not), 3 (nothing); side 0 or 1"""
    k = _next()
    c = _Calls(t)
    c.replace(AIM_ANGLE, 'ip', ret=t.rng.randrange(0x10000), tag=1)
    c.replace(SND_MIDI_PLAY, 'pi', ret=t.rng.randrange(0x100), tag=2)
    # polar_point fills in the point it is given (its out, the second argument): three floats, the same in both runs
    c.replace(POLAR_POINT, 'fip', 0, 3, put=[(1, [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-9, 9)))[0]
                                                 for _ in range(3)])])
    c.replace(BOLT_AIM_A, 'fipi', 0, 4, mem=[(1, 3, 0, 4)])
    t.ret = 'r0'
    state = k % 4
    side = (k // 8) % 2
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x80))
    f = t.rng.uniform
    struct.pack_into('<3f', w, 0x1C, f(-30, 30), f(-30, 30), f(-30, 30))
    struct.pack_into('<2f', w, 0x34, f(-5, 5), f(-5, 5))
    struct.pack_into('<3f', w, 0x40, f(-25, 25), f(-25, 25), f(-25, 25))
    struct.pack_into('<3f', w, 0x4C, f(-25, 25), f(-25, 25), f(-25, 25))
    w[4] = state
    w[5] = side
    # the frame: every fourth one runs the ring's bolts (calls 2, 6 and 18 do, the others do not)
    low = 0 if k in (2, 6, 18) else 1 + k % 3
    struct.pack_into('<H', w, 8, 4 * t.rng.randrange(0x4000) + low)
    if state == 1:
        phase = 0x3F80 + t.rng.randrange(0x80) if (k // 4) % 2 else t.rng.randrange(0, 0x3000)
    else:
        phase = t.rng.randrange(-0x4000, 0x4000)
    struct.pack_into('<i', w, 0x0C, phase)
    speed = t.rng.randrange(0xA01, 0xB00) if (k // 4) % 2 else t.rng.randrange(0, 0xA01)
    struct.pack_into('<i', w, 0x10, speed)
    struct.pack_into('<i', w, 0x58, t.rng.randrange(0x10000))
    hdr = bytes(0x18)
    a = t.bytes(hdr + bytes(w)) + 0x18
    return [a]

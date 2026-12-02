"""tests for match/src/bounce.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

TASK_CREATE, TASK_END, RAND16 = 0x8C079314, 0x8C079474, 0x8C079530
PART_B_MAKE = 0x8C09419C
WAVE_STEP = 0x8C0A76DC                  # FUN_8c0a76dc: the controller's wave step, a recorder here
SIGS = {
    'task_end': 'p', 'task_create': 'ppii>p', 'part_b_make': '-i>p', 'FUN_8c0a76dc': 'p', 'rand16': '>i',
}
# the switch on phase & 3 compares with 0, 1, 2 and 3 (each taken): its fall-through after the 3 (8C0A7A10-8C0A7A12) never runs
UNREACHED = {'bounce_task_update': 'phase & 3 is 0 to 3, each caught by a compare: the switch falls through only for 4 and more'}


def bounce_part_make(t):
    # part_b_make is a recorder: it notes the 15 words of the init struct (x, 30, 0, 0, 0, 0 and the flag byte at
    # +0x38), its extra size, and returns the part's work (a buffer), or 0 one time in four
    c = _Calls(t)
    work = t.buf(0x7C)
    c.replace(PART_B_MAKE, '-i', ret=work if t.u32(0, 3) else 0, tag=1, mem=((0, 15, 0, 4),))
    t.ret = None
    return [t.u32(0, 1), t.u32(0, 255), t.f(-30.0, 30.0)]


def bounce_task_update(t):
    # the controller's work: state, phase, count, height and its speed; part_b_make and the wave step are recorders
    # (the wave step gets a call and changes nothing here); task_end and rand16 are recorders too
    c = _Calls(t)
    c.replace(PART_B_MAKE, '-i', ret=t.buf(0x7C), tag=1, mem=((0, 15, 0, 4),))
    c.replace(WAVE_STEP, 'p', tag=2)
    c.replace(TASK_END, 'p', tag=3)
    c.replace(RAND16, '', ret=t.u32(0, 0xFFFF), tag=4)
    t.ret = None
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x50))
    b[0] = t.rng.choice((0, 1, 1, 1, 1, 2))
    b[1] = t.u32(0, 8)
    b[4:6] = struct.pack('<H', t.rng.choice((0, 0, 0x80, 0x7F, 0x100, 0x7F00, 0x8000, t.u32(0, 0xFFFF))) if t.u32(0, 4) == 0 else 0x80 * t.u32(0, 2))
    struct.pack_into('<f', b, 8, t.rng.choice((-50.0, -46.0, -30.0, -46.5, 0.0)))
    struct.pack_into('<f', b, 0xC, t.rng.uniform(-0.5, 0.5))
    struct.pack_into('<f', b, 0x14, 75.0)
    return [t.bytes(bytes(b)) + 0]


def bounce_task_start(t):
    # task_create is a recorder that returns the work it is given (or 0), as the game's would
    work = t.buf(0x50)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    t.ret = None
    return [t.floats(7, -2.0, 2.0)]


PIECE_6DF8, FLAK_MAKE = 0x8C0A6DF8, 0x8C0A6B54


def spin_piece_make(t):
    # the piece's task (a recorder: it gives back a work of 0x100 bytes, whose extra-room pointer at +0xF0 is set here,
    # or 0 for no room) and the flak maker (a recorder); the spec's kind 0, 1 or other, its flag and spin sign vary
    c = _Calls(t)
    rng = t.rng
    extra = t.buf(0x20)
    work = t.buf(0x100)
    t.poke32(work + 0xF0, extra)
    c.replace(PIECE_6DF8, 'pi', ret=work if rng.random() < 0.75 else 0, tag=2, mem=((0, 0, 0, 0),))
    c.replace(FLAK_MAKE, 'piii', tag=3)
    spec = bytearray(rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', spec, 0x18, rng.uniform(-3, 3), rng.uniform(-3, 3), rng.uniform(-3, 3))
    spec[0x38] = rng.getrandbits(8)
    spec[0x39] = rng.choice((0, 1, 2, 0, 1))
    spec[0x3A] = rng.getrandbits(8)
    spec[0x3B] = rng.choice((0, 1))
    t.ret = 'r0'
    return [t.bytes(bytes(spec))]

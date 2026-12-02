"""tests for match/src/boss_blast.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'njSetMatrix': 'pp', 'njGetMatrix': 'p', 'spin_create': 'ifffpppii', 'FUN_8c08e6c4': 'pf',
    'FUN_8c08e780': 'pf', 'FUN_8c094498': '', 'fade_set': 'iiii', 'fade_start': 'iiiii>p', 'fade_stop': '',
    'snd_midi_play': 'pi', 'sparks_burst_q': 'ipiiffffi', 'bullet_ring_a': 'ppifff', 'bullet_ring_fade': 'ppifff',
    'players_dec_26': '',
}

UNREACHED = {'boss_blast_update': "the switch's compare against 0 (8C08E9B6): the state byte is read unsigned, so it is never below 0"}

OFF = dict(glow_a=0x48, glow_b=0x4C, state=0x50, alpha_a=0x51, alpha_b=0x52, timer=0x54, reach=0x64, scale=0x68,
           phase=0x6C, flash=0x70, flash_alpha=0x74, ring=0x78)


def _blast(t, state, timer):
    """a blast's work (0x7C bytes, the 0x18-byte task header before it) in the given state and timer"""
    rng = t.rng
    matrix = t.bytes(bytes(rng.getrandbits(8) for _ in range(64)))
    hdr = t.bytes(bytes(0x18))
    b = bytearray(0x7C)
    struct.pack_into('<II', b, 0, t.u32(0x8C100000, 0x8C200000), matrix)
    struct.pack_into('<ff', b, 0x48, rng.choice((1.0, 11.5, 11.99, 12.0, 13.0, rng.uniform(0, 14))),
                     rng.choice((1.0, 8.97, 9.0, 9.5, rng.uniform(0, 10))))
    b[0x50] = state
    b[0x51] = rng.choice((0, 250, 251, 254, 255, 255, 255, rng.getrandbits(8)))
    b[0x52] = rng.choice((0, 158, 159, 160, 161, rng.getrandbits(8)))
    struct.pack_into('<H', b, 0x54, timer)
    struct.pack_into('<3f', b, 0x58, rng.uniform(-30, 30), rng.uniform(-40, 40), rng.uniform(-3, 3))
    struct.pack_into('<ff', b, 0x64, rng.uniform(10, 40), rng.uniform(0.3, 3.0))
    b[0x6C] = rng.choice((0, 0, 1, 1, 2, 3))
    struct.pack_into('<f', b, 0x70, rng.uniform(0, 7))
    b[0x74] = rng.choice((0, 7, 8, 9, 10, 200, 255, rng.getrandbits(8)))
    struct.pack_into('<f', b, 0x78, rng.choice((1.0, 3.0, 3.49, 3.5, 3.51, 4.0, rng.uniform(0, 4))))
    t.bytes(bytes(b))
    return hdr + 0x18


def boss_blast_update(t):
    t.shallow = True
    t.ret = None
    rng = t.rng
    state = rng.choice((0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 5, 200, 255))
    if state == 1:
        timer = rng.choice((0x71, 0x98, 0xB4, 0x71, 0x98, 0xB4, 0x70, 0x72, 0x97, 0xB3, rng.randint(0, 200)))
    elif state == 3:
        timer = rng.choice((0, 4, 8, 28, 29, 30, 32, 36, 44, 52, 36, 44, 60, 61, 62, 64, 68, 72, 0x3C, 100, 0x3D, 0x40, rng.randint(0, 70), rng.randint(0, 70)))
    elif state == 4:
        timer = rng.choice((90, 91, 89, rng.randint(0, 120)))
    else:
        timer = rng.randint(0, 100)
    return [_blast(t, state, timer)]


def boss_blast_create(t):
    return [t.u32(0x8C100000, 0x8C200000), t.bytes(bytes(64)), t.f(0.5, 3.0)]

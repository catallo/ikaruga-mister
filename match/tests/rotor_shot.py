"""tests for match/src/rotor_shot.c (tools/difftest.py; match/GUIDE.md says how they are written). A rotor shot's work
(0x68 bytes, its header before it) points at its rotor's work. The draws, the hit list, the object and the bullets are
recorders or shallow; polar_point runs as the game's code."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
OBJ_MAKE = 0x8C08A3E8
BULLET_BURST_B = 0x8C08BE38
POLAR_POINT = 0x8C0796E0
SND_SHOT_PLAY = 0x8C07E1B0
STAGE_BAR_SET, LAMP_MAKE, PIECE_SPAWN, TASK_END = 0x8C08FF98, 0x8C0B5F10, 0x8C08C4F4, 0x8C079474
SETTING = 0x8C174E18
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njRotateY': 'ii', 'njSetMatrix': 'ip', 'obj_model_draw': 'iip>i',
        'model_draw': 'ii>i', 'hit_list_add': 'ip', 'task_create': 'ppii>p', 'obj_make': 'ppiiipp',
        'bullet_burst_b': 'ppiff', 'snd_shot_play': 'pi>i'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case runs at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, b):
    """a task's work: its 0x18-byte header before it, then the bytes b; returns the work's address"""
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return hdr + 0x18


def _rotor(t):
    """a rotor's work (junk, with the fields a shot reads: its spin, its place, its recoil counter)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x154))
    struct.pack_into('<i', b, 0x24, t.rng.getrandbits(16))
    struct.pack_into('<3f', b, 0x54, *(t.rng.uniform(-40, 40) for _ in range(3)))
    struct.pack_into('<i', b, 0x30, t.rng.choice((-200, 0, 37, 150, 900)))
    return _work(t, bytes(b))


def _shot(t, rotor, mode=0, team=0x35, angle=0):
    """a rotor shot's work (0x68 bytes): its rotor, its mode, its angle, its object's team"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x68))
    struct.pack_into('<I', b, 0, rotor)
    b[5] = mode
    struct.pack_into('<i', b, 0xC, angle)
    b[0x2A] = team
    return _work(t, bytes(b))


def rotor_shot_draw(t):
    """a rotor shot's draw, shallow: its mode (the object or the model) and the team's bit 1 (0x10000)"""
    n = _next()
    shot = _shot(t, _rotor(t), mode=n % 2, team=(0x35, 0x37, 0x36, 0x3A)[(n // 2) % 4],
                 angle=t.rng.getrandbits(16))
    t.shallow = True
    t.ret = None
    return [shot]


def rotor_shot_burst(t):
    """a rotor shot's burst: the length and the z offset (floats), the shot's angle, the rotor's recoil; the bullets and
    the sound are recorders (their positions and speeds noted)"""
    n = _next()
    c = _Calls(t)
    c.replace(POLAR_POINT, 'fi-', ret=0, tag=3, put=((1, [0x3F000000 + n, 0x40000000 + n, 0xBF800000]),))
    c.replace(BULLET_BURST_B, 'ppiff', ret=0, tag=1, mem=[(0, 3, 0, 4), (1, 3, 0, 4)])
    c.replace(SND_SHOT_PLAY, 'pi>i', ret=0, tag=2, mem=[(0, 3, 0, 4)])
    t.ret = None
    return [t.f(-40.0, 40.0), _shot(t, _rotor(t), angle=(0x0, 0x4000, 0x7000)[n % 3]), t.f(-6.0, 6.0)]


def rotor_shot_make(t):
    """a rotor shot made of a rotor, a side (0 or 1) and an angle: task_create answers the work or 0; its object
    (obj_make) is a recorder"""
    n = _next()
    base = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x68)))
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=(base + 0x18) if n % 4 else 0, tag=1)
    c.replace(OBJ_MAKE, 'ppiiipp', ret=0, tag=2)
    t.ret = None
    return [_rotor(t), n % 2, t.rng.getrandbits(16)]


# the update: one call per case. dying: the rotor's task is ending; mode; hp (0 or not); r15, r16, r35: the rotor's bytes at
# +0x15, +0x16, +0x35; state; team; idx; fire: the timer is one short of firing (else not); set: the stage setting; u06
UPD = [
    dict(dying=1),                                                        # 0: the rotor is gone: ends
    dict(hp=0, r15=0, team=0x35, set=0),                                  # 1: bursts, team bit 0 set: rotor +6 down
    dict(hp=0, r15=0, team=0x36, set=1),                                  # 2: team bit 0 clear: rotor +7 down
    dict(hp=0, r15=1),                                                    # 3: the rotor holds it: no burst
    dict(hp=5, r15=0),                                                    # 4: hit points left
    dict(hp=5, state=0, r16=1, kind=0xFFFF),                                          # 5: the rotor opens: kind bits cleared, state 1
    dict(hp=5, state=0, r16=0),                                           # 6: waits
    dict(hp=5, state=1, r15=0, idx=0, fire=1, team=0x35, set=0),          # 7: lamp and piece at spot a, team 0x35
    dict(hp=5, state=1, r15=0, idx=1, fire=1, team=0x36, set=1),          # 8: the other team
    dict(hp=5, state=1, r15=0, idx=2, fire=1, team=0x35, set=2),          # 9: spot b
    dict(hp=5, state=1, r15=0, idx=3, fire=1, team=0x36, set=0),          # 10: spot b, the index wraps
    dict(hp=5, state=1, r15=0, idx=1, fire=0),                            # 11: the timer counts: no fire
    dict(hp=5, state=1, r15=1, fire=1),                                   # 12: the rotor holds it
    dict(hp=5, state=2),                                                  # 13: a state no game code sets
    dict(mode=1, r35=0),                                                  # 14: the rotor's sub_count 0: nothing
    dict(mode=1, r35=1),                                                  # 15: the count starts: byte 6 = random 1 to 8
    dict(mode=1, r35=2, u06=1, team=0x35),                                # 16: counts out: burst (team bit 0 set), ends
    dict(mode=1, r35=2, u06=1, team=0x36),                                # 17: counts out: ends, no burst
    dict(mode=1, r35=3, u06=3),                                           # 18: counts down
    dict(mode=1, r35=2, u06=0),                                           # 19: down to 255: no end
    dict(hp=0, r15=0, team=0x35, set=2),                                  # 20: bursts, the third step
    dict(hp=0, r15=1, state=1),                                           # 21: hp out but held, state 1
    dict(hp=5, state=1, r15=0, idx=0, fire=1, team=0x37, set=1),          # 22: team 0x37
]


def _lamp_rotor(t, d):
    """a rotor's work with the fields the update reads set from d"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x154))
    struct.pack_into('<i', b, 0x24, t.rng.getrandbits(16))
    struct.pack_into('<i', b, 0x40, t.rng.randint(-0x4000, 0x4000))
    struct.pack_into('<f', b, 0x44, t.rng.uniform(0.1, 3.0))
    struct.pack_into('<3f', b, 0x54, *(t.rng.uniform(-40, 40) for _ in range(3)))
    struct.pack_into('<HH', b, 0x3C, t.rng.getrandbits(16), t.rng.getrandbits(16))
    b[0x15], b[0x16], b[0x35] = d.get('r15', 0), d.get('r16', 0), d.get('r35', 0)
    hdr = bytearray(0x18)
    hdr[1] = d.get('dying', 0)
    addr = t.bytes(bytes(hdr))
    t.bytes(bytes(b))
    return addr + 0x18


_UN = [0]


def rotor_shot_update(t):
    k = _UN[0]
    _UN[0] += 1
    d = UPD[k % len(UPD)]
    st = d.get('set', t.u32(0, 2))
    t.poke8(SETTING, st)
    rotor = _lamp_rotor(t, d)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x68))
    struct.pack_into('<I', b, 0, rotor)
    struct.pack_into('<H', b, 0x28, d.get('kind', t.rng.choice((0xFFFF, 0x0182, 0xFF7D))))
    b[4], b[5], b[6], b[7] = d.get('state', 0), d.get('mode', 0), d.get('u06', t.u32(0, 255)), d.get('idx', 0)
    target = (16 - 4 * st) & 0xFFFF
    struct.pack_into('<H', b, 8, (target - 1) if d.get('fire') else (t.rng.choice((0, 3)) if d.get('fire') == 0 else 0))
    struct.pack_into('<i', b, 0xC, t.rng.getrandbits(16))
    b[0x2A] = d.get('team', t.rng.choice((0x35, 0x36)))
    struct.pack_into('<H', b, 0x30, d.get('hp', t.rng.randint(1, 100)))
    shot = _work(t, bytes(b))
    lamp = t.buf(0x20)
    c = _Calls(t)
    c.replace(STAGE_BAR_SET, 'p', tag=1)
    # polar_point notes its length and angle and gives a point the test chooses (as the burst test's)
    c.replace(POLAR_POINT, 'fip', tag=7, put=((1, [0x3F000000 + k, 0x40000000 + 3 * k, 0xBF800000 - k]),))
    c.replace(TASK_END, 'p', tag=2)
    c.replace(LAMP_MAKE, 'ipif>p', ret=lamp, tag=3, mem=((1, 3, 0, 4),))
    c.replace(PIECE_SPAWN, 'ippff', tag=4, mem=((2, 3, 0, 4),))
    c.replace(BULLET_BURST_B, 'ppiff', ret=0, tag=5, mem=[(0, 3, 0, 4), (1, 3, 0, 4)])
    c.replace(SND_SHOT_PLAY, 'pi>i', ret=0, tag=6, mem=[(0, 3, 0, 4)])
    t.ret = None
    return [shot]


rotor_shot_update.calls = len(UPD)

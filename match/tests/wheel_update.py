"""tests for match/src/wheel_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The wheel's work (0x7BC
bytes with its task header) is built here from CASES: each call is the next case (a state and what its fields, the core's, the
stage's and the setting are set to), the rest of the work being junk. Everything the update calls is a recorder (_Calls):
it notes its arguments and gives back what the test chooses (the port, the watch, the pellet and homing shot the bounds
are tested on); polar_point and njCalcPointEx write the points the test chooses. __l_mods runs as the game's own."""
import random
import struct

from model import _Calls

STAGE_POS = 0x8C1E7D64
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C: bit 2
SETTING = 0x8C174E18
NEG = 0xFFFFFFFF
A = dict(task_end=0x8C079474, boss_hit_make=0x8C0B93EC, boss_wheel_aim=0x8C0B97D0, boss_wheel_steps=0x8C0B9D30,
         boss_wheel_burst=0x8C0B96C4, wheel_glow_make=0x8C0BA1F4, wheel_sparks=0x8C0BA244, wheel_pieces=0x8C0BA300,
         wheel_watch_make=0x8C0BA370, wheel_orb_make=0x8C0BB9F8, wheel_aim_make=0x8C0BBCD8, boss_timer_create=0x8C08FBA0,
         snd_midi_play=0x8C07DD44, snd_midi_stop=0x8C07DE1C, snd_shot_play=0x8C07E1B0, bullet_burst_b=0x8C08BE38,
         njPushMatrixEx=0x8C05A460, njPopMatrixEx=0x8C05A2DC, njTranslateEx=0x8C05D1F4, njRotateZ=0x8C05AAD0,
         njCalcPointEx=0x8C03C5E4, area_rotate=0x8C08B020, area_add=0x8C08B0A4, polar_point=0x8C0796E0,
         wheel_pellet_make=0x8C0BEF14, homer_create=0x8C0926D4, follow_create=0x8C08E598, piece_spawn=0x8C08C4F4,
         rand16=0x8C079530)
UNREACHED = {'wheel_update': 'two branches no run can test: the switch\'s test for a state below 0 (8C0BA40C) never holds (the state '
                             'is a byte the game zero-extends); and a mode above 2 (8C0BAF20: the mode is only ever set to 0, 1 or 2) '
                             'goes on with the fire\'s flags unset, read from the stack as the update left it, which differs by frame'}
SIGS = {}


def _D(state, **o):
    return (state, o)


def _cases():
    c = [_D(0, dying=1), _D(0, dying=1, shots=1), _D(0, pos=3836.6614), _D(0, pos=3836.67), _D(0, pos=3800.0), _D(0, pos=3900.0)]
    c += [_D(1), _D(1, shots=1)]
    # state 2: the aimed shots (wait a multiple of 32: the side by bit 5, the kind by the count of its side)
    for wait in (0, 0x20, 0x40, 0x60, 0x1F, 0x21, 0x10):
        for setting, cnt in ((0, 0), (0, 2), (1, 0), (2, 3), (0, 1)):
            c.append(_D(2, wait=wait, setting=setting, count=cnt, rot=(_pick(wait, 0), _pick(wait, 1))))
    for r in (10, 11, 12, 13, 22, 23, 0):
        for wait in (0, 0x20):
            c.append(_D(2, wait=wait, rot=(r, r + 1 if r != 23 else 5), count=0x2F if r == 11 else 5))
    c += [_D(2, wait=1, count=0x2F), _D(2, wait=1, count=0x30), _D(2, wait=1, count=0x31), _D(2, wait=0x20, count=0x2F)]
    for av in (-0x20, -0x1F, -0x21, 0, 5):
        c.append(_D(2, wait=3, angle_speed=av))
    for rad in (0.0, 7.99, 7.98, 8.0, 8.01, 20.0):
        c.append(_D(2, wait=3, rad=[rad] * 5))
    # wait above 0x56: the radii grow and shrink by the angle (each arm 0x3333 on)
    for angle in (0x2600, 0x2601, 0x2FFF, 0x3000, 0xC600, 0xC601, 0xCFFF, 0xD000, 0x12601, 0x2700, 0xC700, 0x5000, -0x1000,
                  0x7FFF1234):
        for rads in ([12.0] * 5, [7.0, 8.0, 15.95, 16.0, 17.0], [16.0, 15.999, 8.01, 7.99, 9.0], [0.0, 8.0, 8.0, 16.0, 15.5]):
            c.append(_D(2, wait=0x57, angle=angle, rad=rads))
    c += [_D(2, wait=0x56, angle=0x2700, rad=[12.0] * 5), _D(2, wait=0x58, angle=0xC700, rad=[12.0] * 5)]
    for wait, ts in ((0x1A0, 5), (0x1A1, 5), (0x1A2, 5), (0x1A2, 0x40), (0x1A2, 0x3F), (0x1A2, -5), (0x1A3, 5), (0x300, 0x3F)):
        c.append(_D(2, wait=wait, turn_speed=ts))
    c += [_D(2, wait=0x1C8), _D(2, wait=0x1C7), _D(2, wait=0x1C9), _D(2, wait=0x222), _D(2, wait=0x221), _D(2, wait=0x223)]
    # states 3 and 4
    for st in (3, 4):
        c.append(_D(st, core_angle=0x1000))
    for ca in (0, 0x65FF, 0x6600, 0x6601, 0x67FF, 0x6800, 0x7BFF, 0x7C00, 0x7C01, 0x89FF, 0x8A00, 0x8A01, 0x8DFF, 0x8E00, 0x9800,
               0x9801, 0xF7FF, 0xF800, 0xFA7F, 0xFA80, 0xFFFF, 0x10000, 0x10001, 0x12345, -5):
        for gm in (0, 1):
            c.append(_D(4, core_angle=ca, glow_made=gm, phase=gm, wait=gm * 8 + 3))
    for ca in (0x7C01, 0x9000, 0xFA00):
        for ts, av, wait in ((-0x40, 0x20, 0), (-0x3F, 0x1F, 8), (-0x41, 0x21, 7), (0, 0, 16), (5, 5, 0x11), (-0x40, 0x1F, 1)):
            c.append(_D(4, core_angle=ca, turn_speed=ts, angle_speed=av, wait=wait))
    for rad in (0.0, 0.03, 0.05, 15.95, 15.9, 16.0, 16.5, -1.0):
        for ca in (0x5000, 0x7000, 0xA000):
            c.append(_D(4, core_angle=ca, rad=[rad, rad + 0.0001, rad, 3.0, 17.0]))
    c += [_D(3, core_angle=0x10000), _D(4, core_angle=0x10000, phase=1)]
    # state 5, 6
    for s in (0, 1, 2):
        c.append(_D(5, setting=s))
    for wait in (0x0F, 0x10, 0x11, 0x7F, 0x80, 0x81, 0xFF, 0x100, 0x101, 0x1000):
        for flags, ts, goal in ((0, 5, 0x40), (4, 5, 0x41), (4, 5, 0x40), (4, 5, 0x80), (0, 0x40, 0x40), (0, 0x41, 0x40), (1, 3, 3)):
            c.append(_D(6, wait=wait, flags2c=flags, turn_speed=ts, speed_goal=goal))
    for sr in (0.0, 0.019, 0.02, 0.021, 0.0199999):
        c.append(_D(6, wait=0x20, spark_rate=sr))
    c += [_D(6, wait=0x80, mode=0), _D(6, wait=0x100, sparks=7), _D(6, wait=0x100, core_f24=0)]
    # state 7
    for f25 in (0, 1, 3):
        for life in (0, 12):
            for wait in (0x7F, 0x80, 0x81, 0x9F, 0xA0, 0xC0, 0x100):
                c.append(_D(7, core_f25=f25, life=life, wait=wait))
    c += [_D(8), _D(9), _D(8, port=-1)]
    # state 10
    for pos in (3867.6614, 3867.67, 3867.65, 3000.0):
        for f8, hit in ((0, 1), (1, 1), (1, 0)):
            c.append(_D(10, pos=pos, flag_08=f8, hit_on=hit, turn=0x5900, turn_speed=3))
    for turn in (0x5800, 0x5801, 0x5900, 0x67FF, 0x6800, 0xD800, 0xD801, 0xE7FF, 0xE800, 0x7000, 0x15900, -0x6700, 0x1D900):
        c.append(_D(10, flag_08=0, turn=turn, hit_on=1))
    for ts in (1, 0, -1):
        for hit in (0, 1):
            c.append(_D(10, flag_08=1, turn_speed=ts, hit_on=hit, turn=0x12345 if ts else -0x1234, pos=3000.0))
    # state 11
    for turn in (-0x20, -5, 0, 8, 0x10, 0x11, 0x800F, 0x8010, 0x800E, 0x7FEF, 0x3FFF, 0x4000, 0x4001, 0x7FF0, 0x7FF1, 0x7FF8, 0x7FFF, 0x8000, 0x8001, 0xBFFF,
                 0xC000, 0xC001, 0xC008, 0xFFF0, 0xFFF1, 0xFFF8, 0xFFFF, 0x10000, 0x10005, 0x20000, 0x7FFFFFF0, -0x7FFFFF00):
        c.append(_D(11, turn=turn))
    # the states above 11
    c += [_D(12, turn=0x1234), _D(200, turn=0x1234, phase=2, phase_t=0x30), _D(255, turn=0x1234)]
    # the arms' fall (phase), under each state that goes on to it
    for phase in (1, 2, 3, 4):
        for pt in (0, 1, 0x2F, 0x30, 0x31, 0x5F, 0x60, 0x61, 0x300):
            c.append(_D(12, phase=phase, phase_t=pt))
    c += [_D(12, phase=1, boxes=1), _D(12, phase=2, boxes=0), _D(12, phase=3, boxes=1), _D(12, phase=0, boxes=1),
          _D(12, phase=0, boxes=0), _D(12, phase=2, boxes=1, angle=0x3000)]
    # the points' fire: mode 1 (pellets) and 2 (homing shots) at the multiples of 6/12 and 11, with what the bounds test sees
    bounds = [(31, -1, 0, 0), (31, 1, 0, 0), (31, 0, 0, 0), (30, -1, 0, 0), (-31, 1, 0, 0), (-31, -1, 0, 0), (-31, 0, 0, 0),
              (-30, 1, 0, 0), (0, 0, 41, -1), (0, 0, 41, 1), (0, 0, 41, 0), (0, 0, 40, -1), (0, 0, -41, 1), (0, 0, -41, -1),
              (0, 0, -41, 0), (0, 0, -40, 1), (0, 0, 0, 0), (50, 1, -50, -1), (-50, -1, 50, 1), (31, -1, 41, -1)]
    for mode in (1, 2):
        for k, b in enumerate(bounds):
            c.append(_D(12, mode=mode, sparks=(0, 6, 12, 11, 22, 0)[k % 6] if mode == 1 else (0, 11, 22)[k % 3], bound=b,
                       shots=k % 3, turn=0x100 * k))
        for sp in (0, 1, 5, 6, 7, 11, 12, 13, 18, 22, 24, 33, 36):
            for sh in (0, 1, 2):
                c.append(_D(12, mode=mode, sparks=sp, shots=sh, turn=0x123 * sp - 0x500, bound=(0, 0, 0, 0)))
    c += [_D(12, mode=0, sparks=0)]
    for ts in (3, -7):
        c.append(_D(12, mode=1, sparks=0, turn=0x1000, turn_speed=ts, angle=0x2222, angle_speed=-3))
    # the paths on state, once more with a random work
    c += [_D(s) for s in (0, 1, 2, 4, 5, 6, 7, 9, 10, 11, 12, 3, 8)]
    return c


def _pick(wait, k):
    """the aimed shots' counts: rot[0] and rot[1] for the cases of state 2 (about the kind's limit of 12)"""
    return ((wait // 0x20 + 11 + k) % 24, (wait // 0x20 * 7 + 12 * k + 10) % 24)[k]


CASES = _cases()


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _fakes(t, ports, bound, watch, shot, c1, c2, c3):
    rng = t.rng
    a = A
    pts = [_f(rng.uniform(-4.0, 4.0)) for _ in range(3)]
    arm = [_f(rng.uniform(-30.0, 30.0)) for _ in range(3)]
    c1.replace(a['task_end'], 'p', tag=1)
    c1.replace(a['boss_hit_make'], 'p', tag=2)
    c1.replace(a['boss_wheel_aim'], 'p', tag=3)
    c1.replace(a['boss_wheel_steps'], 'p', tag=4)
    c1.replace(a['boss_wheel_burst'], 'pi', tag=5)
    c1.replace(a['wheel_glow_make'], 'pif', tag=6)
    c1.replace(a['wheel_sparks'], 'p', tag=7)
    c1.replace(a['wheel_pieces'], 'p', tag=8)
    c1.replace(a['wheel_watch_make'], 'p', ret=watch, tag=9)
    c1.replace(a['wheel_orb_make'], 'pcic', tag=10)
    c1.replace(a['wheel_aim_make'], 'fcpiih', tag=11)
    c1.replace(a['boss_timer_create'], 'pppi', tag=12)
    c1.replace(a['snd_midi_play'], 'ph', ret=ports, tag=13)
    c1.replace(a['snd_midi_stop'], 'c', tag=14)
    c1.replace(a['snd_shot_play'], '-h', tag=15)
    c1.replace(a['bullet_burst_b'], 'b12b12cff', tag=16)
    c1.replace(a['njPushMatrixEx'], '', tag=17)
    c1.replace(a['njPopMatrixEx'], '', tag=18)
    c1.replace(a['njTranslateEx'], 'b12', tag=19)
    c1.replace(a['njRotateZ'], 'ii', tag=20)
    c1.replace(a['njCalcPointEx'], 'b12p', tag=21, put=((1, arm),))
    c1.replace(a['area_rotate'], 'ppi', tag=22)
    c1.replace(a['area_add'], 'b8p', tag=23)
    c1.replace(a['rand16'], '', ret=rng.getrandbits(32), tag=24)
    c2.replace(a['polar_point'], 'fi-', tag=25, put=((1, pts),))
    c2.replace(a['wheel_pellet_make'], 'pib12if', ret=shot, tag=26)
    c2.replace(a['piece_spawn'], 'cpb12ff', tag=27)
    c3.replace(a['homer_create'], 'ffpcib12ip', ret=shot, tag=28)
    c3.replace(a['follow_create'], 'cipb12pi', tag=29)


def wheel_update(t):
    t.ret = None
    i = _index(t, 'wheel_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    t.pokef(STAGE_POS, o.get('pos', rng.choice((3000.0, 3836.0, 3837.0, 3867.0, 3868.0, 3900.0))))
    t.poke8(STAGE_FLAGS, o.get('flags2c', rng.choice((0, 4, 2, 6))))
    t.poke8(SETTING, o.get('setting', rng.randint(0, 2)))
    # the core: its task header (the byte at +1 is its dying), then its work
    hdr = bytearray(0x18)
    hdr[1] = o.get('dying', 0)
    t.bytes(bytes(hdr))
    core = bytearray(rng.getrandbits(8) for _ in range(0x380))
    struct.pack_into('<i', core, 0x20, o.get('core_angle', rng.randint(-0x2000, 0x12000)))
    core[0x1C] = rng.getrandbits(8)
    core[0x24] = o.get('core_f24', rng.randint(0, 1))
    core[0x25] = o.get('core_f25', rng.randint(0, 1))
    core[0x27] = rng.randint(0, 1)
    core_addr = t.bytes(bytes(core))
    # the shots each point last made: none, live or ended (the task header is the 0x18 bytes before)
    shots = []
    for k in range(16):
        kind = o.get('shots', rng.randint(0, 2))
        if kind == 0 or rng.random() < 0.2:
            shots.append(0)
            continue
        h = bytearray(0x18)
        h[1] = 1 if (kind == 2 and rng.random() < 0.5) or (kind == 1 and rng.random() < 0.15) else 0
        t.bytes(bytes(h))
        shots.append(t.bytes(bytes(rng.getrandbits(8) for _ in range(0xB0))))
    # the nodes of the arms: each of the four pointers at +0x4C, +0x60, +0x74, +0x88 points at a record with a word at +4
    nodes = []
    for k in range(5):
        n = bytearray(rng.getrandbits(8) for _ in range(0x90))
        for off in (0x4C, 0x60, 0x74, 0x88):
            struct.pack_into('<I', n, off, t.bytes(bytes(rng.getrandbits(8) for _ in range(8))))
        nodes.append(t.bytes(bytes(n)))
    # what the pellet and the homing shot made are (the bounds test reads its place and speed)
    x, vx, y, vy = o.get('bound', rng.choice(((0, 0, 0, 0), (31, -1, 0, 0), (0, 0, 41, -1))))
    pel = bytearray(rng.getrandbits(8) for _ in range(0xB0))
    struct.pack_into('<4f', pel, 0, float(x), float(y), 0.0, 0.0)
    struct.pack_into('<2f', pel, 0x10, float(vx), float(vy))
    t.bytes(bytes(0x18))
    shot = t.bytes(bytes(pel))
    watch = t.bytes(bytes(0x20))
    c1, c2, c3 = _Calls(t), _Calls(t), _Calls(t)
    ports = rng.choice((5, 6, 9, NEG))
    _fakes(t, ports, bound=None, watch=watch, shot=shot, c1=c1, c2=c2, c3=c3)
    b = bytearray(rng.getrandbits(8) for _ in range(0x7BC))

    def s(off, fmt, *v):
        struct.pack_into(fmt, b, off, *v)

    rot = o.get('rot', (rng.randint(0, 23), rng.randint(0, 23)))
    s(0x00, '<I', core_addr)
    s(0x04, '<b', o.get('port', rng.choice((-1, 3, 7))))
    s(0x05, '<B', state)
    s(0x06, '<B', o.get('mode', rng.randint(0, 2)))
    s(0x07, '<B', o.get('life', rng.randint(0, 12)))
    s(0x08, '<B', o.get('flag_08', rng.randint(0, 1)))
    s(0x09, '<B', o.get('boxes', rng.randint(0, 1)))
    s(0x0A, '<B', o.get('hit_on', rng.randint(0, 1)))
    s(0x0E, '<B', o.get('glow_made', rng.randint(0, 1)))
    s(0x10, '<2H', *rot)
    s(0x14, '<H', o.get('count', rng.randint(0, 0x30)))
    s(0x18, '<i', o.get('turn', rng.randint(-0x2000, 0x12000)))
    s(0x1C, '<i', o.get('turn_speed', rng.randint(-0x45, 0x45)))
    s(0x20, '<i', o.get('angle', rng.randint(-0x2000, 0x12000)))
    s(0x24, '<i', o.get('angle_speed', rng.randint(-0x25, 0x25)))
    s(0x28, '<H', o.get('wait', rng.randint(0, 0x300)))
    s(0x2A, '<H', o.get('sparks', rng.choice((0, 6, 12, 11, 22, 5, 100))))
    s(0x2C, '<3f', *[rng.uniform(-30.0, 30.0) for _ in range(3)])
    s(0x78, '<48f', *[rng.uniform(-30.0, 30.0) for _ in range(48)])
    s(0x138, '<16I', *shots)
    s(0x178, '<i', o.get('speed_goal', rng.choice((0x40, 0x80, 0x41, 0x20, 0x70))))
    s(0x17C, '<f', rng.uniform(0.2, 1.0))
    s(0x180, '<B', o.get('phase', 0 if rng.random() < 0.6 else rng.randint(0, 3)))
    s(0x182, '<H', o.get('phase_t', rng.randint(0, 0x70)))
    s(0x184, '<5B', *[rng.randint(0, 1) for _ in range(5)])
    s(0x18C, '<5f', *o.get('rad', [rng.uniform(-2.0, 20.0) for _ in range(5)]))
    s(0x1A0, '<5f', *[rng.uniform(-3000.0, 3000.0) for _ in range(5)])
    s(0x1F0, '<5f', *[rng.uniform(-20.0, 20.0) for _ in range(5)])
    s(0x204, '<f', rng.uniform(0.0, 0.05))
    s(0x208, '<5I', *nodes)
    s(0x3AC, '<I', rng.getrandbits(32))
    s(0x3B0, '<B', rng.randint(0, 1))
    s(0x3B1, '<B', rng.randint(0, 1))
    s(0x3B4, '<f', rng.uniform(0.0, 5.0))
    s(0x3B8, '<f', o.get('spark_rate', rng.uniform(0.0, 0.03)))
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]


wheel_update.calls = len(CASES)

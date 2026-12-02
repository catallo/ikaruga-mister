"""tests for match/src/rotor_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The rotor's work
(0x154 bytes after its 0x18-byte header) is built with the fields that steer the update; each of the calls takes the next
case from CASES (a state and what its counters are set to), the rest of the work being junk. What the update calls (the
shots, hubs, chain, timer, beams, sounds, bullets, blast, polar_point) is a recorder (_Calls) noting its arguments and
giving back what the test chooses; rotor_settle, rand16, rand_f, njCos, njSqrt and angle_diff run as the game's own."""
import random
import struct

from model import _Calls
from common import ARENA

W = 0x154
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C: bit 2: the hurt rotor's limits fall
PATH_Y = 0x8C1E7E7C             # stage_state_q.path_pos.y
SHIPS = 0x8C1E7E88
PLAY_MODE = 0x8C174E4C
SETTING = 0x8C174E18
FRAME_RUN = 0x8C174E04
RAND_SEED = 0x8C174E90
A = dict(rotor_shot_make=0x8C0B4088, hub_make=0x8C0B54B4, chain_make=0x8C0B58DC, boss_timer_create=0x8C08FBA0,
         lbeam_make=0x8C0939E4, snd_midi_play=0x8C07DD44, snd_midi_playing=0x8C07E710, snd_midi_stop=0x8C07DE1C,
         snd_midi_play_wait=0x8C07DF58, snd_shot_play=0x8C07E1B0, bullet_create=0x8C08B5FC,
         boss_blast_create=0x8C08EE58, players_dec_26=0x8C08260C, task_end=0x8C079474, bonus_keep_set=0x8C08EEA8,
         polar_point=0x8C0796E0)
UNREACHED = {'rotor_update': 'the switch\'s test for a state below 0 (8C0B42D0) never holds: the state is a byte the game zero-extends'}
SIGS = {}
NEG = 0xFFFFFFFF


def _cases():
    c = [(0, {}), (0, dict(y=3.0))]
    c += [(1, dict(y=50.0)), (1, dict(y=10.2)), (1, dict(y=10.35)), (1, dict(y=10.34))]
    c += [(2, dict(open=0x7000, size=0.5, alpha=0.5)), (2, dict(open=0x5000, size=1.0, alpha=1.0)),
          (2, dict(open=0x6000, size=0.5, alpha=0.99)), (2, dict(open=0x6001, size=1.0, alpha=1.5)),
          (2, dict(open=0x7EFF, size=0.9, alpha=0.2)), (2, dict(open=0x7F00, size=0.2, alpha=0.2)),
          (2, dict(open=0x7000, size=0.99, alpha=1.0))]
    c += [(3, dict(timer=t)) for t in (30, 115, 130, 90, 120, 181, 180, 0, 31, 129)]
    # state 4: the ways to its end, the beams, the spins' limits, the ship
    c += [(4, dict(te=1)), (4, dict(level=0)), (4, dict(level=5, beams=-1)), (4, dict(level=7, beams=-1, la=0)),
          (4, dict(level=9, beams=-1, la=3, lb=0)), (4, dict(level=9, beams=-1, la=3, lb=3)),
          (4, dict(level=6, beams=-1, la=3, lb=3))]
    c += [(4, dict(flag4=1, lim_b=0x40, lim_c=0x60, beams=-1, la=3, lb=3, level=9)),
          (4, dict(flag4=1, lim_b=0x1F, lim_c=0x30, beams=-1, la=3, lb=3, level=9)),
          (4, dict(flag4=1, lim_b=0x20, lim_c=0x40, beams=-1, la=3, lb=3, level=9)),
          (4, dict(flag4=1, lim_b=0x11, lim_c=0x41, beams=-1, la=3, lb=3, level=9)),
          (4, dict(flag4=1, lim_b=0x10, lim_c=0x3F, beams=-1, la=3, lb=3, level=9)),
          (4, dict(flag4=0, lim_b=0x40, lim_c=0x60, beams=-1, la=3, lb=3, level=9))]
    for bt in (0, 89, 90, 91, 0xB3, 0xB4, 0xB5, 0x100):
        c.append((4, dict(beams=0, beam_time=bt, level=8, timer=0x20 + bt % 4)))
    # the first limit's steps: (8 - level) * setting table + 0x40
    for diff, level in ((0, 6), (1, 7), (2, 8), (0, 2), (1, 12)):
        lim = (8 - level) * (16, 24, 32)[diff] + 0x40
        for d in (0, 1):
            for rec in (lim + 3, lim - 3, lim, -lim, -lim + 3, -lim - 3):
                c.append((4, dict(beams=0, beam_time=0xB5, level=level, diff=diff, dir_a=d, rec0=rec,
                                  timer=0x41 + 4 * (rec % 3) + (1 if rec % 2 else 0))))
    for sd in (0x800, 0x1000, 0x1001, 0xFFF, 0x2000, 0x3000, 0x3001, 0x3800, -0x2800 - 0x4000 * 0, -0x6800, 0x7000, 0x4800,
               0x7FFF):
        for pc in (-1, 0, 3):
            c.append((4, dict(beams=0, beam_time=0xB5, level=6, spin_diff=sd, port_c=pc, timer=0x41)))
    # the limits, every direction against the recoils
    for da in (0, 1):
        for db in (0, 1):
            for dc in (0, 1):
                for r in range(4):
                    c.append((4, dict(beams=0, beam_time=0x20, dir_a=da, dir_b=db, dir_c=dc, level=6,
                                      timer=0x84 + 4 * r, lim_a=0x60, lim_b=0x50, lim_c=0x40,
                                      rec=((70, 70, 70), (-70, -70, -70), (0x60, 0x50, 0x40), (-0x60, -0x50, -0x40))[r])))
                c.append((4, dict(beams=0, beam_time=0x20, dir_a=da, dir_b=db, dir_c=dc, level=6, timer=0x88,
                                  lim_a=0x60, lim_b=0x50, lim_c=0x40, rec=(5, -5, 0))))
                c.append((4, dict(beams=0, beam_time=0x20, dir_a=da, dir_b=db, dir_c=dc, level=6, timer=0x88,
                                  lim_a=0x60, lim_b=0x50, lim_c=0x40, rec=(-5, 5, 0x41))))
    c += [(4, dict(beams=0, beam_time=0x20, level=6, timer=0x81)), (4, dict(beams=0, beam_time=0x20, level=6, timer=0x80)),
          (4, dict(beams=0, beam_time=0x20, level=6, timer=0x84)), (4, dict(beams=0, beam_time=0x20, level=6, timer=0x82))]
    # the ship
    for pm in (0, 1, 2, 3):
        for sts in ((2, 2), (2, 1), (1, 2), (1, 1)):
            for far in (0, 1):
                c.append((4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=pm, sts=sts, far=far,
                                  near=(pm + far) % 2)))
    for x, y in ((1.0, 1.0), (-1.0, -1.0), (0.0, 0.0), (1.0, -1.0), (-1.0, 1.0)):
        for dx in (0.0, -0.024, 0.024, -0.03, 0.03):
            c.append((4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=1, sts=(2, 2), xy=(x, y), near=0,
                              drift_x=dx, px=4.99 if dx > 0 else -4.99)))
    for dy in (0.0, 0.049, -0.049, 0.06, -0.06):
        for y in (3.0, -3.0, 0.0):
            c.append((4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=1, sts=(2, 2), xy=(2.0, y), near=0,
                              drift_y=dy, dist=1)))
    c += [(4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=2, sts=(2, 2), xy=(40.0, 30.0), dist=1)),
          (4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=1, sts=(2, 2), xy=(-40.0, -30.0), dist=1)),
          (4, dict(beams=0, beam_time=0x20, level=6, timer=0x100, pm=1, sts=(2, 2))),
          (4, dict(beams=0, beam_time=0x20, level=6, timer=0x101, pm=1, sts=(2, 2)))]
    for dy, y in ((0.05, 30.0), (-0.05, -30.0)):
        c.append((4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=1, sts=(2, 2), xy=(40.0, y), drift_y=dy)))
    for dx in (0.025, -0.025):
        c.append((4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=1, sts=(2, 2), xy=(-1.0 if dx > 0 else 1.0, 1.0),
                          drift_x=dx)))
    c += [(4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=1, sts=(2, 2), xy=(1.0, 1.0), drift_x=0.0,
                   px=-4.999000072479248)),
          (4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=1, sts=(2, 2), xy=(-1.0, 1.0), drift_x=0.0,
                   px=4.999000072479248)),
          (4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=3, sts=(2, 2), xys=((30.0, -40.0), (40.0, 30.0)))),
          (4, dict(beams=0, beam_time=0x20, level=6, timer=0x120, pm=3, sts=(2, 2), xys=((40.0, 30.0), (30.0, -40.0))))]
    c += [(4, dict(beams=-1, level=9, la=3, lb=3, timer=3000)), (4, dict(beams=0, beam_time=0x20, timer=3000)),
          (4, dict(beams=-1, level=9, la=3, lb=3, timer=2999)), (4, dict(beams=-1, level=9, la=3, lb=3, timer=3001))]
    c += [(5, dict(port_c=-1)), (5, dict(port_c=3)), (7, dict(port_c=-1)), (7, dict(port_c=3))]
    for t in (0, 1, 2, 3, 4, 5, 6, 7, 8, 0x96, 0x97, 0x98, 0xB3, 0xB4, 0xB5, 0x13A, 0x13B, 0x13C, 0x12C, 0x4A, 0x4B, 0x64,
              0x65, 0xE0, 0x120):
        c.append((6, dict(timer=t, sub=3)))
        c.append((6, dict(timer=t, sub=0x10)))
    c.append((6, dict(timer=0x97, sub=0x0F)))
    c += [(8, dict(dz=-0.1)), (8, dict(dz=-0.175)), (8, dict(dz=-0.2)), (8, dict(dz=-0.2, dy=-0.5, y=-149.0)),
          (8, dict(dz=-0.2, dy=-1.0, y=-149.0)), (8, dict(dz=-0.2, dy=-0.99, y=-149.0)),
          (8, dict(dz=-0.2, dy=-1.5, y=-148.0)), (8, dict(dz=-0.2, dy=-0.5, y=-149.4)),
          (8, dict(dz=-0.2, dy=-0.5, y=-149.6)), (8, dict(dz=-0.2, dy=-1.5, y=-150.0)),
          (8, dict(dz=-0.2, dy=-1.5, y=-149.0)), (8, dict(dz=-0.2, dy=-0.5, y=0.0))]
    c += [(9, {}), (200, {}), (4, dict(te=1, rec=(1, 2, 3))), (0, {})]
    return c


CASES = _cases()


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _put(t, addr, fmt, *v):
    struct.pack_into(fmt, t.mem, addr - ARENA, *v)


def _fakes(t, c, port, ports):
    r = c.replace
    pts = [list(struct.unpack('<3I', struct.pack('<3f', *[t.rng.uniform(-12.0, 12.0) for _ in range(3)])))]
    r(A['rotor_shot_make'], 'pci', tag=1)
    r(A['hub_make'], 'pic', tag=2)
    r(A['chain_make'], 'p', tag=3)
    r(A['boss_timer_create'], 'pppi', tag=4)
    r(A['lbeam_make'], 'fccppppc', tag=5)
    r(A['snd_midi_play'], 'ph', ret=port, tag=6)
    r(A['snd_midi_playing'], 'ch', ret=ports, tag=7)
    r(A['snd_midi_stop'], 'c', tag=8)
    r(A['snd_midi_play_wait'], 'ch', tag=9)
    r(A['snd_shot_play'], 'ph', tag=10)
    r(A['bullet_create'], 'i--iifff', tag=11, mem=((1, 3, 0, 4), (2, 3, 0, 4)))
    r(A['boss_blast_create'], 'ppf', tag=12)
    r(A['players_dec_26'], '', tag=13)
    r(A['task_end'], 'p', tag=14)
    r(A['bonus_keep_set'], 'c', tag=15)
    r(A['polar_point'], 'fi-', tag=16, put=((1, pts[0]),))


def rotor_update(t):
    t.ret = None
    i = _index(t, 'rotor_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke32(RAND_SEED, rng.getrandbits(32))
    t.poke32(FRAME_RUN, rng.getrandbits(8))
    diff = o.get('diff', rng.randint(0, 2))
    t.poke8(SETTING, diff)
    t.poke8(STAGE_FLAGS, 4 if o.get('flag4', rng.randint(0, 1)) else rng.choice((0, 2)))
    t.pokef(PATH_Y, rng.uniform(-3.0, 3.0))
    pm = o.get('pm', rng.randint(0, 3))
    t.poke8(PLAY_MODE, pm)
    sts = o.get('sts', (rng.choice((1, 2, 2)), rng.choice((1, 2, 2))))
    far = o.get('far', rng.randint(0, 1))
    near = o.get('near', 0)
    ships = []
    for k in range(2):
        b = bytearray(rng.getrandbits(8) for _ in range(0x134))
        b[3] = sts[k]
        if 'xys' in o:
            x, y = o['xys'][k]
        elif 'xy' in o:
            x, y = o['xy']
        elif near:
            x, y = rng.uniform(-10, 10), rng.uniform(-10, 10)
        else:
            x, y = rng.uniform(-40, 40) * (1 if (k == far) else 0.6), rng.uniform(-40, 40)
        if pm == 3 and 'xy' in o and 'xys' not in o:
            x, y = x * (1 + 0.5 * k), y * (1 + 0.5 * k) * (1 if k == far else -1)
        struct.pack_into('<2f', b, 0x60, x, y)
        ships.append(t.bytes(bytes(b)))
    t.poke32(SHIPS, ships[0])
    t.poke32(SHIPS + 4, ships[1])
    c = _Calls(t)
    port = rng.choice((5, 6, 9))
    ports = rng.choice((NEG, 3, 7))
    _fakes(t, c, port, ports)
    b = bytearray(rng.getrandbits(8) for _ in range(W))
    for off in range(0, W, 4):
        if rng.random() < 0.5:
            struct.pack_into('<f', b, off, rng.uniform(-30.0, 30.0))

    def s(off, fmt, *v):
        struct.pack_into(fmt, b, off, *v)

    lim = (8 - o.get('level', 6)) * (16, 24, 32)[diff] + 0x40
    rec = o.get('rec', (o.get('rec0', rng.randint(-abs(lim) - 20, abs(lim) + 20)), rng.randint(-0x60, 0x60), rng.randint(-0x60, 0x60)))
    sd = o.get('spin_diff', rng.randint(-0x7000, 0x7000))
    base = rng.randint(-0x8000, 0x8000)
    s(0x04, '<B', state)
    s(0x05, '<B', o.get('level', rng.randint(1, 14)))
    s(0x06, '<B', o.get('la', rng.randint(0, 7)))
    s(0x07, '<B', o.get('lb', rng.randint(0, 7)))
    s(0x08, '<2f', o.get('alpha', rng.uniform(-1.0, 1.5)), o.get('size', rng.uniform(0.0, 1.5)))
    s(0x10, '<4b', rng.choice((-1, 3)), rng.choice((-1, 4)), o.get('port_c', rng.choice((-1, 0, 3))),
      o.get('port_d', rng.choice((-1, 2))))
    s(0x14, '<B', rng.randint(0, 1))
    s(0x15, '<B', 0)
    s(0x16, '<B', rng.randint(0, 1))
    s(0x17, '<B', o.get('te', 0))
    s(0x18, '<H', o.get('timer', rng.randint(0, 0x200)))
    s(0x1C, '<3i', base + sd, base, rng.randint(-0x8000, 0x8000))
    s(0x28, '<3i', *rec)
    s(0x34, '<B', 0)
    s(0x35, '<B', o.get('sub', rng.randint(0, 0x10)))
    s(0x36, '<3B', o.get('dir_a', rng.randint(0, 1)), o.get('dir_b', rng.randint(0, 1)), o.get('dir_c', rng.randint(0, 1)))
    s(0x3A, '<3H', o.get('lim_a', rng.randint(0x10, 0x80)), o.get('lim_b', rng.randint(0x10, 0x80)),
      o.get('lim_c', rng.randint(0x20, 0x80)))
    s(0x48, '<3i', rng.randint(-0x8000, 0x8000), rng.randint(-0x8000, 0x8000), rng.randint(-0x8000, 0x8000))
    s(0x54, '<3f', o.get('px', rng.uniform(-8.0, 8.0)), o.get('y', rng.uniform(-20.0, 130.0)), rng.uniform(-130.0, 0.0))
    s(0x60, '<i', o.get('open', rng.randint(0, 0x7F00)))
    s(0x7C, '<i', rng.randint(-0x8000, 0x8000))
    s(0x84, '<3f', o.get('drift_x', rng.uniform(-0.03, 0.03)), o.get('drift_y', o.get('dy', rng.uniform(-0.06, 0.06))),
      o.get('dz', rng.uniform(-0.3, 0.0)))
    s(0x110, '<b', o.get('beams', rng.choice((-1, 0))))
    s(0x112, '<H', o.get('beam_time', rng.randint(0, 0x100)))
    hdr = bytes(0x18)
    work = t.bytes(hdr + bytes(b)) + 0x18
    return [work]


rotor_update.calls = len(CASES)

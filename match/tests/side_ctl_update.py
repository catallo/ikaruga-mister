"""tests for match/src/side_ctl_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
(0x290 bytes, its header before it) is built per call from CASES (a state and what its sides, frame, progress, glows, port and
sparks are set to), the rest junk; the two ships are 0x134-byte blobs in the ships table, the camera's work a small buffer.
What the update calls (the camera tweens, the sides' set-up, follow, arrival, spins, waves, strips, sparks, fire and place, the
sounds, the fades, the lists and the stage's objects) is a recorder (_Calls) noting its arguments and giving back what the case
chooses; rand16 and rand_f run as the game's own."""
import random
import struct

from model import _Calls

G_FRAME_RUN = 0x8C174E04
SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
FADE_BUSY = 0x8C17540C
A = dict(tween_int_start=0x8C07FF14, tween_float_start=0x8C080058, hold_side_init=0x8C0CF0D8, hold_follow=0x8C0CDA34,
         hold_arrived=0x8C0CD628, hold_spin_make=0x8C0CF5CC, hold_burst_wave=0x8C0CF6A0, hold_strip_make=0x8C0CEF98,
         spark_mat_make=0x8C0CE73C, side_ctl_fire=0x8C0CF868, side_ctl_place=0x8C0CF790, snd_midi_play=0x8C07DD44,
         fade_set=0x8C07A3FC, fade_start=0x8C07A788, fade_stop=0x8C07A81C, task_list_free=0x8C0794B0,
         stage_objs_e=0x8C0CD1E0, stage_clear_lists=0x8C094498, players_dec_26=0x8C08260C)
UNREACHED = {'side_ctl_update': 'the switch\'s test for a state below 0 (8C0CF9AC) never holds: the state is a byte the game '
                                'zero-extends; and in state 3 the test frame < 0x104 (8C0CFEB6) always holds after frame < 0x100 '
                                'did, so its exit (8C0CFEBA) never runs'}
SIGS = {}
NEG = -1
SIDES = ((0, 0), (1, 1), (NEG, NEG), (0, NEG), (NEG, 1), (1, 0), (NEG, 0), (1, NEG))


def _cases():
    c = []
    for fr in (24, 23, 25, 0, 0xFFFF, 0x118):
        c.append((0, dict(frame=fr)))
    for pr in (0, 0x71D7, 0x71D8, 0x71D9, 0x7200, 0x77D7, 0x77D8, 0x77D9, 0x7FFF, -5, -0x7200, 0x7FFFFFF0, 0x40000):
        for arr in (0, 1):
            for gf in (0, 1):
                c.append((1, dict(progress=pr, arr=arr, gfr=gf, port=NEG if gf == arr else 4, sides=SIDES[(pr + arr) % 8])))
    for sd in SIDES:
        for gf in (0, 1, 2, 3, 0x100, 0x101):
            c.append((1, dict(progress=0x7800, sides=sd, gfr=gf, arr=0, alpha=0xF0, port=NEG)))
    for al in (0, 0xF0, 0xF1, 0xF2, 0xFE, 0xFF, 0x7F):
        c.append((1, dict(progress=0x7800, sides=(0, 1), gfr=1, arr=1, alpha=al)))
    for sd in SIDES:
        for fr in (0, 29, 30, 31, 32, 49, 50, 51, 65, 66, 67, 0xFFFF):
            c.append((2, dict(sides=sd, frame=fr, gfr=fr & 1)))
    for gf in (0, 1, 2, 3, 0x100):
        c.append((2, dict(sides=(0, 1), frame=10, gfr=gf)))
    c.append((2, dict(sides=(0, 1), frame=0xFFFF, gfr=3)))
    for sd in SIDES:
        for fr in (0, 34, 35, 36, 64, 65, 66, 100, 254, 255, 256, 0x100, 0x103, 0x104, 0xFFFF):
            for gf in (0, 1):
                c.append((3, dict(sides=sd, frame=fr, gfr=gf ^ (fr & 1), mode=(0x10, 0, 0x30, 0xEF)[(fr + gf) % 4])))
    for g2 in (0.0, 0.1, 0.15, 0.1500001, 0.1501, 0.2, 2.45, -1.0):
        c.append((3, dict(sides=(0, 1), frame=7, g2=g2, gfr=2)))
    for gf in (0, 1, 2, 3, 0x100, 0x101):
        c.append((3, dict(sides=(0, 1), frame=7, gfr=gf)))
    for sd in SIDES:
        for mode in (0x10, 0x00, 0x20, 0x0F, 0xFF):
            for gf in (0, 1):
                c.append((3, dict(sides=sd, frame=9, gfr=gf, mode=mode, mode2=mode ^ 0x10)))
    for al in (0, 1, 16, 17, 18, 255, 0x80):
        c.append((4, dict(glow_alpha=al, frame=3)))
    for fr in (0, 39, 40, 41, 67, 68, 69, 0xFFFF):
        c.append((4, dict(frame=fr, glow_alpha=40)))
    c.append((4, dict(frame=68, sides=(NEG, NEG))))
    c.append((5, {}))
    for fb in (0, 1, 2, 0xFF):
        c.append((6, dict(fade_busy=fb)))
    c += [(7, {}), (200, dict(sparks=1)), (255, dict(sides=(NEG, 0)))]
    # the tail: the sparks and the sides' places, under a state with nothing of its own (4 at frame 3)
    for sp in (0, 1, 2, 0x80, 0xFF):
        for sd in SIDES:
            c.append((4, dict(frame=3, sparks=sp, sides=sd)))
    c += [(s, {}) for s in (0, 1, 2, 3, 4, 5, 6)]
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def side_ctl_update(t):
    t.ret = None
    i = _index(t, 'side_ctl_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke32(G_FRAME_RUN, o.get('gfr', rng.randint(0, 0x7F)))
    t.poke8(FADE_BUSY, o.get('fade_busy', rng.randint(0, 1)))
    c1, c2 = _Calls(t), _Calls(t)
    port = rng.choice((2, 5, 0xFFFFFFFF))
    r = c1.replace
    r(A['tween_int_start'], 'cppii', tag=1)
    r(A['tween_float_start'], 'cppif', tag=2)
    r(A['hold_side_init'], 'ip', tag=3)
    r(A['hold_follow'], 'ip', tag=4)
    r(A['hold_arrived'], 'p', ret=int(o.get('arr', rng.randint(0, 1))), tag=5)
    r(A['hold_spin_make'], 'pi', tag=6)
    r(A['hold_burst_wave'], 'pi', tag=7)
    r(A['hold_strip_make'], 'iipif', tag=8)
    r(A['spark_mat_make'], 'ip', tag=9)
    r(A['side_ctl_fire'], 'pi', tag=10)
    c2.replace(A['side_ctl_place'], 'pi', tag=11)
    c2.replace(A['snd_midi_play'], 'ph', ret=port, tag=12)
    c2.replace(A['fade_set'], 'cccc', tag=13)
    c2.replace(A['fade_start'], 'iiiii', tag=14)
    c2.replace(A['fade_stop'], '', tag=15)
    c2.replace(A['task_list_free'], 'ii', tag=16)
    c2.replace(A['stage_objs_e'], '', tag=17)
    c2.replace(A['stage_clear_lists'], '', tag=18)
    c2.replace(A['players_dec_26'], '', tag=19)
    ships = []
    for k in range(2):
        b = bytearray(rng.getrandbits(8) for _ in range(0x134))
        b[0x9E] = o.get('mode', rng.choice((0, 0x10, 0x60, 0x50, 0x73))) if k == 0 else o.get('mode2', rng.choice((0, 0x10, 0x60, 0x50)))
        struct.pack_into('<f', b, 0x34, rng.uniform(-3, 3))
        struct.pack_into('<f', b, 0x38, rng.uniform(-3, 3))
        ships.append(t.bytes(bytes(b)))
    t.poke32(SHIPS, ships[0])
    t.poke32(SHIPS + 4, ships[1])
    t.poke32(CAM, t.bytes(bytes(rng.getrandbits(8) for _ in range(0x20))))
    t.poke32(0x8C175098, rng.getrandbits(32))
    t.poke32(0x8C174E90, rng.getrandbits(32))      # rand_seed
    t.poke8(0x8C200E1C, rng.randint(0, 1))
    b = bytearray(rng.getrandbits(8) for _ in range(0x290))

    def s(off, fmt, *v):
        struct.pack_into(fmt, b, off, *v)

    s(0x00, '<B', state)
    s(0x01, '<2b', *o.get('sides', (rng.choice((-1, 0, 1)), rng.choice((-1, 0, 1)))))
    s(0x04, '<b', o.get('port', rng.choice((NEG, 3))))
    s(0x06, '<H', o.get('frame', rng.choice((0, 24, 3, 40, 68, 0x1000))))
    for off in range(0x08, 0x20, 4):
        s(off, '<f', rng.uniform(-30, 30))
    s(0x98, '<i', o.get('progress', rng.randint(0, 0x8000)))
    s(0x152, '<B', o.get('alpha', rng.choice((0, 15, 40, 0xFE, 0xFF))))
    s(0x153, '<B', o.get('sparks', rng.randint(0, 1)))
    s(0x158, '<3f', *[rng.uniform(0, 3) for _ in range(3)])
    s(0x164, '<f', o.get('g2', rng.choice((0.0, 0.1, 0.5, 2.45))))
    if 'glow_alpha' in o:
        s(0x152, '<B', o['glow_alpha'])
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]


side_ctl_update.calls = len(CASES)

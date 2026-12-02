"""tests for match/src/fig8_core_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The core's work (0x168
bytes after its 0x18-byte task header) is built per call from CASES (a state and what its counters, places, flags and shots
are set to), the rest junk. What the update calls (the sounds, the boss timer, the stage's objects, the spins, rings, bursts,
bolts, homing shots, bullets, matrix and motion calls) is a recorder (_Calls): it notes its arguments and gives back what the
case chooses; polar_point and njCalcPointEx write what the test chooses. njCos, rand16, rand_f, team_setting and __l_mods run as
the game's own. The two models' mixes use fmac in the game: the check allows for its unrounded product."""
import random
import struct

from model import _Calls

SECTION = 0x8C1E7D39            # stage_state_q +0x15
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C: bit 2: the level goes up
PATH = 0x8C1E7E68               # the stage path's angles (+0x144), the fourth (+0x150), its place (+0x154)
SETTING = 0x8C174E18
LIMITS = 0x8C114700
WAVE_FLAG = 0x8C200E1C
NEG = 0xFFFFFFFF
A = dict(boss_timer_create=0x8C08FBA0, snd_midi_play=0x8C07DD44, snd_midi_stop=0x8C07DE1C, snd_midi_vol=0x8C07DE7C,
         snd_stop_all=0x8C07E450, snd_midi_play_wait=0x8C07DF58, snd_midi_move=0x8C07DE98, players_dec_26=0x8C08260C,
         stage_objs_c=0x8C0CA1DC, stage_objs_d=0x8C0CA2F0, fig8_spins=0x8C0CB238, ring_wave_a=0x8C0CA42C,
         ring_wave_b=0x8C0CA4F4, ring_wave_c=0x8C0CA5B8, ring_bolts_update=0x8C0CA678, aim_at_players=0x8C0CA394,
         wave_spawn=0x8C08CC78, fig8_burst_step=0x8C0CA928, fig8_arms_step=0x8C0CACF4, bullet_ring=0x8C08BAF4,
         homer_fire=0x8C0CA344, ring_bolt_make=0x8C0CC7A0, polar_point=0x8C0796E0, motion_step=0x8C07CC64,
         njPushMatrixEx=0x8C05A460, njPopMatrixEx=0x8C05A2DC, njTranslateEx=0x8C05D1F4, njRotateX=0x8C05A9A0,
         njRotateY=0x8C05AA34, njRotateZ=0x8C05AAD0, njCalcPointEx=0x8C03C5E4)
UNREACHED = {'fig8_core_update': 'the switch\'s test for a state below 0 (8C0CB2AC) never holds: the state is a byte the game zero-extends'}
SIGS = {}


def _D(state, **o):
    return (state, o)


def _cases():
    c = []
    for st in (0, 1, 2):
        for sec in (2, 3):
            c.append(_D(0, setting=st, section=sec))
    c += [_D(0, setting=0, section=2, wave=1), _D(0, setting=1, section=0)]
    c += [_D(1, section=2), _D(1, section=1), _D(1, section=3), _D(1, section=2, glow=1)]
    for fr in (0, 89, 90, 91, 0xFFFF, 0x100):
        c.append(_D(2, frame=fr))
    for bl in (0.0, 128.0, 16384.0, 30000.0, 32511.0, 32512.0, 32513.0, 32639.0, 32640.0, 32641.0, 40000.0):
        c.append(_D(3, blend=bl))
    for dec in (0.0, 0.0199, 0.02, 0.05):
        for al in (0, 0xFC, 0xFD, 0xFE, 0xFF):
            c.append(_D(4, spin_decay=dec, glow_alpha=al, frame=3))
    for fr in (0, 88, 89, 90, 91, 148, 149, 150, 151, 0xFFFF, 0x4000):
        c.append(_D(4, frame=fr, glow_alpha=0x40))
    for gs in (-1.0, 0.0, 0.2, 0.35, 5.0):
        for fr in (0, 399, 400, 401, 0x4AF, 0x4B0, 0x4B1, 0xFFFF):
            for st in (0, 1, 2):
                if (gs > 1 and st) or (gs < 1 and fr in (0, 0x4AF, 0x4B1)) or (gs == 0.2 and fr in (399, 401)):
                    continue
                c.append(_D(5, glow_scale=gs, frame=fr, setting=st))
    for st in (0, 1, 2):
        c.append(_D(5, setting=st, frame=0x4B0))
    for fr in (0, 0x4AF, 0x4B0, 0x4B1, 0xFFFF):
        for ph in (0, 1, 2, 3):
            c.append(_D(6, frame=fr, burst_phase=ph))
    for fr in (0, 0x436, 0x437, 0x438, 0x439, 0xFFFF):
        c.append(_D(7, frame=fr))
    # state 8 (and the end of 7): the shots' ring's step, its turn, the timer
    for st in (0, 1, 2):
        for step in (0, 5, 0x1554, 0x1555, 0x1556, 0x1FFF, 0x2000, 0x2001, -5, 0x7FFFFFF0):
            c.append(_D(8, setting=st, shot_step=step, turn=7, fl=0, frame=4))
    for fl in (0, 4, 6, 2):
        for fr in (0, 1, 3, 4, 8, 0xFFFC):
            for side in (0, 1):
                for turn in (0, -0x1C0, -0x1BF, 0x1BF, 0x1C0, 5, -5, -0x1C1, 0x1C1, 0x7FFFFFF0):
                    c.append(_D(8, shot_step=0x7FFF, turn=turn, fl=fl, frame=fr, side=side))
    for te in (0, 1, 2):
        c.append(_D(8, timer_end=te, shot_step=0x7FFF, turn=3, frame=5))
        c.append(_D(8, timer_end=te, shot_step=0, turn=3, frame=5, port_a=-1, port_b=-1))
    for fr in (0x437, 0x438):
        c.append(_D(7, frame=fr, shot_step=0x7FFF, turn=2, timer_end=1))
    for al in (0, 15, 16, 29, 30, 31, 0xFF, 5):
        for gl in (0, 1):
            c.append(_D(9, glow=gl, glow_alpha=al, frame=3))
    for fr in (0, 88, 89, 90, 0xFFFF):
        c.append(_D(9, frame=fr, glow=1, glow_alpha=40))
    for bl in (0.0, 32.0, 100.0, 32735.0, 32736.0, 32737.0, 32767.0, 32768.0, 50000.0):
        c.append(_D(10, blend=bl))
    for wave in (0, 1):
        for sec in (0, 3, 4, 5, 255):
            c.append(_D(11, wave=wave, section=sec))
    for gap in (6, 7, 8, 9, 10, 11, 12, 13, 14, 0, 1, 0xFFFF):
        for fr in ((gap >> 1) - 1, (gap >> 1), (gap >> 1) + 1, 0xFFFF, 3):
            c.append(_D(12, ring_gap=gap, frame=fr & 0xFFFF, ring_speed=3.75))
    c += [_D(13), _D(200), _D(255)]
    # the tail, under states 3 (without the view) and 11 (with it)
    for cnt in (4, 6):
        for sf in (0, 1, 2):
            for sfr in (0, 1, 4, 5, 6, 10, 0xFFFF, 0xFFFB):
                c.append(_D(2, shots_on=1, shot_count=cnt, shot_frame=sfr, shots=sf, frame=3, shot_step=0x1000, shot_angle=0x12345))
    c += [_D(2, shots_on=0, shot_count=4, shot_frame=0, shots=1, frame=3)]
    for st in (2, 12, 11):
        c.append(_D(st, shots_on=1, shot_count=6, shot_frame=10, shots=2, frame=3, ring_gap=40, section=0))
    for pm in (0, 1):
        for fl in (0, 1):
            for team in (0, 1, 2, 3):
                for gap in (0, 3, 5, 6, 7, 11, 12, 13, 24, 25, 0xFFFF):
                    for fired in (0, 1) if pm else (0,):
                        c.append(_D(2, port_music=-1 if pm else 3, firing=fl, team=team, gap=gap, fired=fired, frame=3,
                                    shots_on=0))
    for gl in (0, 1):
        for gfr in (0, 1, 2, 3, 0xFE, 0xFF):
            c.append(_D(2, glow=gl, glow_frames=gfr, frame=3))
    for fl in (0, 4, 2, 6):
        for team in (0, 1, 2, 3):
            c.append(_D(2, fl=fl, team=team, frame=3))
    c += [_D(s) for s in (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12)]
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def fig8_core_update(t):
    t.ret = None
    i = _index(t, 'fig8_core_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke8(SETTING, o.get('setting', rng.randint(0, 2)))
    t.poke8(SECTION, o.get('section', rng.choice((0, 1, 2, 3, 4, 5))))
    t.poke8(STAGE_FLAGS, o.get('fl', rng.choice((0, 2, 4, 6))))
    t.poke8(WAVE_FLAG, o.get('wave', rng.randint(0, 1)))
    for k, lim in enumerate((6, 12, 24)):
        t.poke8(LIMITS + k, lim)
    for k in range(3):
        t.pokef(PATH + 4 * k, rng.uniform(-3.0, 3.0))
    t.poke32(PATH + 0x0C, rng.randint(-0x4000, 0x4000))
    t.pokef(PATH + 0x10, rng.uniform(-50, 50))
    t.pokef(PATH + 0x14, rng.uniform(-50, 50))
    t.pokef(PATH + 0x18, rng.uniform(-50, 50))
    for k in range(3):
        t.poke32(PATH + 4 * k, rng.randint(-0x8000, 0x8000))
    # the homing shots the core's ring last made: none, live or ending (the task header's dying is at +1)
    shots = []
    for k in range(6):
        kind = o.get('shots', rng.randint(0, 2))
        if kind == 0 or rng.random() < 0.2:
            shots.append(0)
            continue
        h = bytearray(0x18)
        h[1] = 1 if (kind == 2 and rng.random() < 0.5) or (kind == 1 and rng.random() < 0.15) else 0
        shots.append(t.bytes(bytes(h) + bytes(rng.getrandbits(8) for _ in range(0xB0))) + 0x18)
    made = t.bytes(bytes(0x18) + bytes(0xB0)) + 0x18
    c1, c2, c3 = _Calls(t), _Calls(t), _Calls(t)
    ports = rng.choice((5, 6, 9, NEG))
    r = c1.replace
    r(A['boss_timer_create'], 'pppi', tag=1)
    r(A['snd_midi_play'], 'ph', ret=ports, tag=2)
    r(A['snd_midi_stop'], 'c', tag=3)
    r(A['snd_midi_vol'], 'iii', tag=4)
    r(A['snd_stop_all'], '', tag=5)
    r(A['snd_midi_play_wait'], 'ch', tag=6)
    r(A['snd_midi_move'], 'cp', tag=7)
    r(A['players_dec_26'], '', tag=8)
    r(A['stage_objs_c'], '', tag=9)
    r(A['stage_objs_d'], '', tag=10)
    r(A['fig8_spins'], 'p', tag=11)
    r(A['ring_wave_a'], 'pf', tag=12)
    r(A['ring_wave_b'], 'pf', tag=13)
    r(A['ring_wave_c'], 'p', tag=14)
    r(A['ring_bolts_update'], 'p', tag=15)
    r(A['aim_at_players'], 'p', ret=rng.getrandbits(32), tag=16)
    r(A['wave_spawn'], 'cpPcfff'.replace('P', 'p'), tag=17)
    r(A['fig8_burst_step'], 'p', tag=18)
    r(A['fig8_arms_step'], 'p', tag=19)
    pts = [_f(rng.uniform(-4.0, 4.0)) for _ in range(3)]
    arm = [_f(rng.uniform(-30.0, 30.0)) for _ in range(3)]
    c2.replace(A['bullet_ring'], 'ib12b12cfffff', tag=20)
    c2.replace(A['homer_fire'], 'fib12ip', ret=made, tag=21)
    c2.replace(A['ring_bolt_make'], 'fffipi', tag=22)
    c2.replace(A['polar_point'], 'fi-', tag=23, put=((1, pts),))
    c3.replace(A['motion_step'], 'ciipf', tag=24)
    c3.replace(A['njPushMatrixEx'], '', tag=25)
    c3.replace(A['njPopMatrixEx'], '', tag=26)
    c3.replace(A['njTranslateEx'], 'b12', tag=27)
    c3.replace(A['njRotateX'], 'ii', tag=28)
    c3.replace(A['njRotateY'], 'ii', tag=29)
    c3.replace(A['njRotateZ'], 'ii', tag=30)
    c3.replace(A['njCalcPointEx'], 'b12p', tag=31, put=((1, arm),))
    b = bytearray(rng.getrandbits(8) for _ in range(0x168))
    for off in range(0x20, 0x130, 4):
        if rng.random() < 0.5:
            struct.pack_into('<f', b, off, rng.uniform(-30.0, 30.0))

    def s(off, fmt, *v):
        struct.pack_into(fmt, b, off, *v)

    s(0x00, '<B', state)
    s(0x01, '<b', o.get('port_music', rng.choice((-1, 3))))
    s(0x02, '<b', o.get('port_a', rng.choice((-1, 3))))
    s(0x03, '<b', o.get('port_b', rng.choice((-1, 4))))
    s(0x04, '<B', o.get('team', rng.randint(0, 3)))
    s(0x06, '<B', o.get('timer_end', rng.randint(0, 1)))
    s(0x07, '<B', o.get('glow', rng.randint(0, 1)))
    s(0x08, '<B', o.get('glow_alpha', rng.choice((0, 15, 40, 0xFE, 0xFF))))
    s(0x09, '<B', o.get('glow_frames', rng.randint(0, 3)))
    s(0x10, '<f', rng.uniform(0.2, 3.0))
    s(0x18, '<f', rng.uniform(0.0, 4.0))
    s(0x1C, '<f', o.get('spin_decay', rng.choice((0.0, 0.01, 0.02, 0.03))))
    s(0x20, '<f', o.get('glow_scale', rng.choice((-1.0, 0.0, 3.0))))
    s(0x64, '<H', o.get('frame', rng.choice((0, 3, 89, 90, 150, 400, 0x4B0, 0x438, 0x1000))))
    s(0x74, '<3i', rng.randint(-0x8000, 0x8000), rng.randint(-0x8000, 0x8000), rng.randint(-0x8000, 0x8000))
    s(0x80, '<f', o.get('blend', rng.uniform(0.0, 40000.0)))
    s(0x84, '<B', rng.randint(0, 1))
    s(0x85, '<B', rng.randint(0, 1))
    s(0xA0, '<B', o.get('burst_phase', rng.randint(0, 3)))
    s(0xAD, '<B', o.get('side', rng.randint(0, 1)))
    s(0xB8, '<i', o.get('turn', rng.randint(-0x200, 0x200)))
    s(0xBC, '<B', o.get('shots_on', rng.randint(0, 1)))
    s(0xBD, '<B', o.get('shot_count', rng.choice((4, 6))))
    s(0xBE, '<H', o.get('shot_frame', rng.choice((0, 5, 10, 1, 7, 0xFFFF))))
    s(0xC0, '<i', o.get('shot_angle', rng.randint(-0x20000, 0x20000)))
    s(0xC4, '<i', o.get('shot_step', rng.randint(0, 0x2100)))
    s(0xC8, '<6I', *shots)
    s(0xE0, '<B', o.get('firing', rng.randint(0, 1)))
    s(0xE1, '<B', o.get('fired', rng.randint(0, 3)))
    s(0xE2, '<H', o.get('gap', rng.choice((0, 3, 6, 11, 12, 30))))
    s(0xE4, '<i', rng.getrandbits(31))
    s(0xE8, '<3f', *[rng.uniform(0.0, 5.0) for _ in range(3)])
    s(0x114, '<H', o.get('ring_gap', rng.choice((6, 7, 12, 13))))
    s(0x118, '<f', o.get('ring_speed', rng.uniform(0.5, 4.0)))
    work = t.bytes(bytes(0x18) + bytes(b)) + 0x18
    return [work]


fig8_core_update.calls = len(CASES)

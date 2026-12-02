"""tests for match/src/boss1.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import random
import struct

from common import ARENA
from model import BANKS, _object

CAMERA = 0x8C1E7E90             # the camera's work: its distance at +8
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C
DIFFICULTY = 0x8C174E18
SECONDS = 0x8C200DE8            # the boss's seconds left, twice

UNREACHED = {'boss1_update': 'the switch is on a byte the game extends first, so its test for a negative value (8C09AB78) never holds',
             'boss1_phase': 'the switch is on a byte the game extends first, so its test for a negative value (8C09A200) never holds'}

SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi',
    'njRotateZ': 'pi', 'njSetMatrix': 'pp', 'njGetMatrix': 'p', 'njCalcPointEx': 'pp', 'njSin': 'i>f',
    'njCos': 'i>f', 'rand_f': '>f', 'rand16': '>i',
    'obj_model_draw_motion': 'fiipi>i', 'obj_model_draw_nodes_motion': 'fiipppi>i', 'obj_model_draw': 'iip>i',
    'hit_list_add': 'ip', 'sprite_draw_here_z': 'fiib8i', 'boss1_draw_arm': 'p',
    'FUN_8c09c55c': 'pb12b12c', 'snd_shot_play': 'pi>i', 'snd_midi_play': 'pi>i', 'bullet_burst_a': 'b12b12',
    'spin_create': 'ifffpppii', '__l_modu': 'ii>i', '__l_mods': 'ii>i', 'tumbler_create': 'b12b12ich',
    'FUN_8c09d374': 'fcpi', 'wave_spawn': 'cppcfff', 'snd_midi_stop': 'i', 'snd_midi_playing': 'ii>i', 'boss1_draw_core': 'p', 'boss1_sweep': 'p', 'boss1_point': 'p',
    'boss1_wobble': 'p', 'boss1_arms': 'pcc', 'boss1_spin_a': 'pc', 'boss1_spin_b': 'p', 'boss1_hurt': 'p',
    'boss1_phase': 'p>i', 'boss1_fire': 'ph', 'stage_bar_set': 'p', 'tween_int_start': 'ippii',
    'snd_midi_play_wait': 'ii>i', 'boss_timer_create': 'pppi', 'aim_turn_to': 'ipii>i', 'bolt_aim_b': 'fib12i',
    'follow_create': 'iippb8i>p', 'snd_shot_stop': 'i', 'snd_shot_move': 'ip', 'bullet_create': 'ib12b12iifff',
    'bonus_keep_set': 'i', 'boss_blast_create': 'ppf', 'players_dec_26': '', 'task_end': 'p',
    'motion_step': 'iiipf>i', 'boss1_node_save_arm': 'p', 'model_nodes_close': 'p',
}


def _call_index(t, name):
    """which of the 25 calls this is (the generator is seeded by it: tools/difftest.py), to plan the coverage"""
    for s in range(25):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _boss(t, fields=(), size=0x2D0):
    """a boss's work (0x2D0 bytes, the 0x18-byte task header before it): junk, with the floats and angles it uses
    made plausible, then the given fields (offset, struct format, values)"""
    rng = t.rng
    hdr = t.bytes(bytes(0x18))
    b = bytearray(rng.getrandbits(8) for _ in range(size))
    for off in (0x14, 0x18, 0x1C, 0x20):
        struct.pack_into('<f', b, off, rng.uniform(0.0, 3.0))
    for off in (0x24, 0x28, 0x2C, 0x30, 0x34, 0x38, 0x48, 0x4C, 0x50, 0x94, 0x98, 0x9C):
        struct.pack_into('<f', b, off, rng.uniform(-30.0, 30.0))
    for off in (0x3C, 0x40, 0x44, 0xA0, 0xA4, 0xA8, 0x180, 0x184):
        struct.pack_into('<i', b, off, rng.randrange(-0x10000, 0x10000))
    for off in (0x100, 0x104, 0x108, 0x10C, 0x110, 0x114, 0x118, 0x11C, 0x120, 0x12C, 0x174, 0x178, 0x2CC):
        struct.pack_into('<f', b, off, rng.uniform(-2.0, 8.0))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    addr = t.bytes(bytes(b))
    return addr


def _camera(t):
    cam = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x20)))
    t.poke32(cam + 8, t.u32(0, 40))
    t.poke32(CAMERA, cam)
    return cam


def boss1_draw_core(t):
    t.shallow = True
    t.ret = None
    rng = t.rng
    return [_boss(t, [(0xFE, '<B', (rng.choice((0, 1, 1, 1)),)), (0xFF, '<B', (rng.choice((0, 0, 1)),)),
                      (0xFD, '<B', (rng.choice((0, 1, 1)),))])]


def boss1_draw(t):
    t.shallow = True
    t.ret = None
    rng = t.rng
    _camera(t)
    return [_boss(t, [(0xFE, '<B', (rng.choice((0, 1)),)), (0xFF, '<B', (rng.choice((0, 1)),)),
                      (0xFD, '<B', (rng.choice((0, 1)),)), (0xAC, '<B', (rng.choice((0, 1)),)),
                      (0x128, '<B', (rng.choice((0, 0x40, 0xFF)),)), (0x170, '<B', (rng.choice((0, 0x41, 0xFF)),)),
                      (0x171, '<B', (rng.choice((0, 1)),)), (0x172, '<B', (rng.choice((0, 1)),)),
                      (0x120, '<f', (rng.choice((0.0, -1.0, 2.5)),)), (0x178, '<f', (rng.choice((0.0, -1.0, 7.5)),))])]


def boss1_sweep(t):
    t.shallow = True
    t.ret = None
    rng = t.rng
    return [_boss(t, [(0x48, '<f', (rng.choice((-3.0, 0.0, 0.0, 2.0, rng.uniform(-5, 5))),))])]


def boss1_point(t):
    t.shallow = True
    t.ret = None
    return [_boss(t)]


def boss1_wobble(t):
    t.shallow = True
    t.ret = None
    return [_boss(t)]


def boss1_arms(t):
    t.shallow = True
    t.ret = None
    return [_boss(t), t.u32(0, 255), t.u32(0, 255)]


def boss1_spin_a(t):
    t.shallow = True
    t.ret = None
    return [_boss(t), t.rng.choice((0, 1, 7, 0x100))]


def boss1_hurt(t):
    t.shallow = True
    t.ret = None
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 1, 2, 0x44)))
    return [_boss(t)]


# boss1_phase: what each of the 25 calls does: (substate, fields, difficulty, seconds)
def _phase_plan():
    HP = 0xC4                                        # the arm hit object's hit points
    return [
        (0, {}, 0, 50),
        (1, {0x18: 0.0, 0x54: 0xFFFF}, 0, 50), (14, {}, 1, 50),
        (2, {}, 2, 50),
        (3, {0x12: 0x40, 0x0E: 3, 0x03: 1}, 0, 11),                  # volley, difficulty 0; motion ends, count 4, seconds > 10
        (3, {0x12: 0x40, 0x0E: 0, 0x03: 1}, 1, 2),                   # difficulty 1; ends with seconds < 3: returns 1
        (3, {0x12: 0x40, 0x0E: 1, 0x03: 1}, 2, 3),                  # difficulty 2; seconds >= 3: back to 2
        (3, {0x12: 0x41, 0x0E: 2, 0x03: 0}, 0, 30),                  # no volley, motion not over
        (3, {0x12: 0x10, 0x0E: 4, 0x03: 1}, 1, 10),                   # count 4 with 8 seconds: not enough
        (4, {0x03: 1}, 0, 50), (0xD, {0x03: 1}, 0, 50),
        (5, {0xAD: 1, HP: 5}, 0, 50), (5, {0xAD: 0}, 0, 50),
        (6, {0xAD: 1, HP: 5, 0x18: 17.5, 0x03: 1}, 0, 50), (6, {0xAD: 1, HP: 5, 0x18: 3.0, 0x03: 0}, 0, 50),
        (7, {}, 1, 50),
        (8, {0x12: 0x10, 0x100: 1.0, 0x104: 0.001, 0x170: 0x10}, 0, 50),            # grows
        (8, {0x12: 0x4B, 0x100: 7.5, 0x104: 0.02, 0x170: 0xFF}, 0, 50),              # grown: no more
        (8, {0x12: 0x4C, 0x171: 0, 0x0F: 3}, 0, 50),                                # the burst, difficulty 0, last one
        (8, {0x12: 0x80, 0x171: 1, 0x0F: 0}, 2, 50),                                # difficulty 2, kind 1
        (9, {0xAD: 1, HP: 5}, 0, 50),
        (10, {0x03: 1}, 0, 3), (10, {0x03: 1}, 0, 2),
        (0, {0xAD: 1, HP: 0, 0x171: 0}, 0, 50),                                     # hurt (substate 0xB)
        (0xC, {0x03: 1}, 0, 50),
    ]


def boss1_phase(t):
    t.shallow = True
    t.ret = 'r0'
    rng = t.rng
    sub, fields, diff, secs = _phase_plan()[_call_index(t, 'boss1_phase')]
    t.poke8(DIFFICULTY, diff)
    t.poke32(SECONDS, secs << 16 | secs)
    f = [(0x0D, '<B', (sub,)), (0xC4, '<H', (rng.randrange(1, 100),)), (0xAD, '<B', (0,)), (0x03, '<B', (rng.choice((0, 1)),))]
    for off, v in fields.items():
        f.append((off, '<f' if off in (0x18, 0x100, 0x104, 0x174) else '<H' if off in (0x12, 0xC4, 0x54) else '<B', (v,)))
    return [_boss(t, f)]


STATE_FLAG15 = 0x8C1E7D59      # stage_state_q.flags[15]
STATE_UNK18 = 0x8C1E7D3C       # stage_state_q +0x18
FRAME_RUN = 0x8C174E04
SHIPS = 0x8C1E7E88

# the work's fields by name: offset and format
W = dict(state=(0, 'B'), motion=(1, 'B'), mflags=(2, 'b'), done=(3, 'B'), hide=(4, 'B'), arm_a=(5, 'B'), arm_b=(6, 'B'),
         sub=(0xD, 'B'), snd_a=(0x10, 'b'), snd_b=(0x11, 'b'), timer=(0x12, 'H'), step=(0x14, 'f'), frame=(0x18, 'f'),
         step2=(0x1C, 'f'), px=(0x24, 'f'), py=(0x28, 'f'), pz=(0x2C, 'f'), rot1=(0x40, 'i'), aimx=(0x48, 'f'),
         aimy=(0x4C, 'f'), body_kind=(0x54, 'H'), body_hp=(0x5C, 'H'), sx=(0x94, 'f'), sy=(0x98, 'f'), srot1=(0xA4, 'i'),
         unk_ac=(0xAC, 'B'), unk_ad=(0xAD, 'B'), aim_step=(0xB4, 'i'), aim_ang=(0xB8, 'i'), arm_kind=(0xBC, 'H'),
         arm_hp=(0xC4, 'H'), spin_stop=(0xFC, 'B'), unk_fd=(0xFD, 'B'), unk_fe=(0xFE, 'B'), unk_ff=(0xFF, 'B'),
         glow_a=(0x100, 'f'), glow_b=(0x104, 'f'), pointx=(0x108, 'f'), pointy=(0x10C, 'f'), glow_alpha=(0x128, 'B'),
         glow_scale=(0x12C, 'f'), core_kind=(0x130, 'H'), core_hp=(0x138, 'H'), flash=(0x170, 'B'), flash2=(0x178, 'f'),
         angle=(0x180, 'i'), angle_step=(0x184, 'i'), unk_2c9=(0x2C9, 'B'), fall=(0x2CC, 'f'))


def _w(**kw):
    return [(W[k][0], '<' + W[k][1], (v,)) for k, v in kw.items()]


def _update_plan():
    """what each of the 25 calls does: (state, fields, difficulty, flag15, g_frame_run). Positions are short numbers
    (multiples of 1/4) where the game's fused multiply-add and our two instructions must give the same bits. The
    calls' places matter: the stub's answers (aim_turn_to's at call 0 is 0, boss1_phase's at call 12 is 3) go by them"""
    return [
        (6, dict(timer=0x38, arm_hp=5, aim_step=0x20, angle_step=0x7F), 0, 1, 0),   # 0: three bolts; aim 0: the low clamp
        (0, {}, 0, 0, 0),
        (1, {}, 0, 0, 0),
        (2, dict(timer=300, done=1), 1, 1, 0),
        (3, dict(timer=31), 2, 1, 0),
        (4, dict(frame=0.0), 0, 1, 0),
        (5, dict(frame=17.5, done=1), 1, 1, 0),
        (6, dict(timer=0x10, arm_hp=5, aim_step=0x20), 2, 1, 0),                    # difficulty 2: four bolts
        (6, dict(timer=0x30, arm_hp=5, aim_step=0x100, angle_step=0x80), 1, 1, 4),   # other: two bolts
        (6, dict(timer=0x38, arm_hp=5), 2, 1, 1),                                   # difficulty 2: five bolts
        (7, dict(done=1), 0, 1, 0),
        (9, dict(done=1), 0, 1, 0),
        (0x14, dict(), 2, 1, 0),                                                    # boss1_phase answers 3
        (0xB, dict(done=1), 0, 1, 0),
        (0xC, dict(timer=30, frame=20.0, angle_step=0x80, step=1.0, step2=1.0), 0, 1, 0),
        (0xC, dict(timer=40, frame=25.0, angle_step=0x7F, glow_alpha=0xFB, glow_a=1.0, glow_b=0.0, glow_scale=1.0), 0, 1, 0),
        (0xD, dict(timer=0x20, core_hp=1, glow_scale=4.0), 2, 1, 0),
        (0xD, dict(timer=0x38, core_hp=5, glow_scale=7.0), 0, 1, 0),
        (0xE, dict(unk_ff=1, frame=60.0, glow_alpha=1, step=0.1, done=1), 0, 1, 0),
        (0x10, dict(), 0, 1, 0),
        (0x12, dict(), 0, 1, 0),
        (0x16, dict(py=83.0), 0, 1, 0),
        (0x17, dict(body_hp=0), 0, 1, 0),                                           # no hit points: state 0x18
        (0x1B, dict(), 0, 1, 0),                                                    # past the table
        (0x1A, dict(body_kind=2, arm_kind=0x82, core_kind=2), 0, 1, 0),
    ]


def boss1_update(t):
    t.shallow = True
    t.ret = None
    rng = t.rng
    state, fields, diff, flag15, run = _update_plan()[_call_index(t, 'boss1_update')]
    t.poke8(DIFFICULTY, diff)
    t.poke8(STATE_FLAG15, flag15)
    t.poke8(STATE_UNK18, rng.choice((0, 1)))
    t.poke8(STAGE_FLAGS, rng.choice((0, 0, 4)))
    t.poke32(FRAME_RUN, run)
    ships = t.bytes(bytes(rng.getrandbits(8) for _ in range(0x100)))
    t.poke32(SHIPS, ships)
    t.poke32(SHIPS + 4, ships + 0x80)
    f = _w(state=state, snd_a=rng.choice((-1, 5)), body_hp=rng.randrange(1, 999), unk_ac=1,
           unk_fe=rng.choice((0, 1)), unk_ff=rng.choice((0, 0, 1)), body_kind=0, arm_kind=0, core_kind=0, timer=rng.randrange(0, 0x400),
           arm_hp=rng.randrange(1, 99), core_hp=rng.randrange(1, 99), done=rng.choice((0, 1)))
    for off in (0x24, 0x28, 0x2C, 0x94, 0x98, 0x9C, 0x30, 0x34, 0x38):
        f.append((off, '<f', (rng.randrange(-16, 17) / 4.0,)))
    f += _w(**fields)
    return [_boss(t, f)]


def boss1_end(t):
    t.shallow = True
    t.ret = None
    return [_boss(t)]


def boss1_node_hit(t):
    t.shallow = True
    t.ret = None
    return [_boss(t, [(4, '<B', (t.rng.choice((0, 0, 1)),))])]


def boss1_create(t):
    """deep: task_create (its memory fails on the last five calls), the nodes of a model of 14 objects (bank 3) and
    the three hit objects are the game's own"""
    rng = t.rng
    prev = first = 0
    for _ in range(14):
        o = _object(t)
        if prev:
            struct.pack_into('<I', t.mem, prev - ARENA + 0x30, o)
        else:
            first = o
        prev = o
    t.poke32(BANKS + 0x40 * 3 + 0x28, t.bytes(struct.pack('<5I', 0, 0, first, 0, 0)))
    t.poke8(STATE_UNK18, rng.choice((0, 1)))
    t.ret = None
    return []


def boss1_arm_draw(t):
    t.shallow = True
    t.ret = None
    rng = t.rng
    _camera(t)
    hdr = t.bytes(bytes(0x18))
    b = bytearray(rng.getrandbits(8) for _ in range(0x94))
    for off in (0x08, 0x0C, 0x10, 0x24, 0x28, 0x2C):
        struct.pack_into('<f', b, off, rng.uniform(-30.0, 30.0))
    for off in (0x14, 0x18, 0x1C):
        struct.pack_into('<i', b, off, rng.randrange(-0x10000, 0x10000))
    return [t.bytes(bytes(b))]


def boss1_fire(t):
    t.ret = None
    rng = t.rng
    start = rng.choice((0, 60, 300, 600, rng.randrange(0, 700)))
    time = rng.choice((start, start + 1, start + 2, rng.randrange(0, 700)))
    t.poke8(DIFFICULTY, rng.choice((0, 1, 2)))
    return [_boss(t, [(8, '<H', (time,)), (0xA, '<H', (rng.choice((0, 0, 1, 5, 18)),)),
                      (0xC, '<B', (rng.randrange(0, 256),)), (5, '<B', (rng.randrange(0, 256),)),
                      (6, '<B', (rng.randrange(0, 256),))]), start]


def boss1_spin_b(t):
    t.shallow = True
    t.ret = None
    return [_boss(t)]

"""tests for match/src/stage_enemy.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CAM = 0x8C1E7E90
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'motion_step': 'iiipf>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'njCalcPointEx': 'pp',
    'obj_model_draw_motion': 'fiipi>i', 'model_draw': 'ii', 'hit_list_add': 'ip', 'stage_bar_set': 'p',
    'kill_fx': 'ippifi', 'snd_shot_play': 'pi>i', 'follow_create': 'iippii>p', 'bullet_create': 'ippiifff>p',
    'rand_f': '>f', 'rand16': '>i', 'part_make': 'ppipp', 'part_move': 'p', 'aim_turn_to': 'ipii>i',
    'njSin': 'i>f', 'njCos': 'i>f', 'motion_last': 'ii>f', 'bolt_aim_b': 'fib12i', 'bolt_fire': 'ib12b12i',
    'wisp_aim_a': 'fib12i', 'aim_angle': 'ip>i', 'enemy_kind0': 'p>i', 'enemy_kind1': 'p>i', 'enemy_kind2': 'p>i',
    'enemy_create': 'pi>p', 'pod_step': 'pp>i', 'part_a_make': 'pi>p', 'part_b_make': 'pi>p',
}
DAT_COUNT = 0x8C174E18
MAKER_A, MAKER_B = 0x8C093ED4, 0x8C09419C
INIT0, INIT1, INIT2 = 0x8C095870, 0x8C095B10, 0x8C095D88
KIND0 = 0x8C095764                   # the kinds' updates (not this file's): the game's own code runs
KIND1 = 0x8C0958A8
KIND2 = 0x8C095B5C


def _work(t, fields, n=0x94):
    addr = t.bytes(bytes(0x18))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _common(t):
    return [
        (0x00, '<B', (t.u32(0, 1),)),
        (0x04, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))),
        (0x10, '<3f', (t.rng.uniform(-3, 3), t.rng.uniform(-3, 3), t.rng.uniform(-1, 1))),
        (0x1C, '<i', (t.u32(0, 0xFFFF),)),
        (0x20, '<i', (t.u32(0, 0xFFFF),)),
        (0x24, '<i', (t.u32(0, 0xFFFF),)),
        (0x30, '<H', (t.rng.choice((0, 1, 1, 1)),)),
        (0x68, '<B', (t.rng.choice((0, 1, 1)),)),
        (0x69, '<B', (t.u32(0, 1),)),
        (0x6A, '<B', (t.u32(0, 1),)),
        (0x6B, '<B', (t.u32(0, 2),)),
        (0x6C, '<f', (t.rng.uniform(0, 4),)),
        (0x2A, '<B', (t.u32(0, 3),)),
        (0x8C, '<I', (t.rng.choice((KIND0, KIND1, KIND2)),)),
    ]


def enemy_create(t):
    t.ret = 'r0'
    t.shallow = True
    return [t.u32(0, 0x40), t.u32(0, 0x40)]


def enemy_update(t):
    t.shallow = True
    t.ret = None
    t.poke32(CAM, 0)
    c = _Calls(t)
    for addr, tag in ((KIND0, 1), (KIND1, 2), (KIND2, 3)):
        c.replace(addr, 'p', ret=t.rng.choice((0, 0, 0, 1)), tag=tag)
    return [_work(t, _common(t))]


def enemy_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    return [_work(t, _common(t))]


def _rec(t, kind, count=None, step=None, delay=None, flag6=None, flag7=None, amp=None, vx=None):
    """a stage record (0x40 bytes: speed +0x18, amplitude +0x24, offset +0x28, the tail +0x38); returns its address"""
    r = t.rng
    b = bytearray(0x40)
    struct.pack_into('<3f', b, 0x18, r.uniform(-2, 2) if vx is None else vx, r.uniform(-2, 2), r.uniform(-1, 1))
    struct.pack_into('<2f', b, 0x24, r.choice((-1, 1)) * r.uniform(1, 40) if amp is None else amp, r.uniform(-40, 40))
    b[0x39] = kind
    b[0x3A] = r.choice((0, 1, 2, 5, 8, 12)) if count is None else count
    b[0x3B] = r.choice((0, 1, 2, 3)) if step is None else step
    b[0x3C] = r.choice((0, 3, 10, 21)) if delay is None else delay
    b[0x3E] = r.choice((0, 1)) if flag6 is None else flag6
    b[0x3F] = r.choice((0, 1)) if flag7 is None else flag7
    return t.bytes(bytes(b))


def _enemy(t, rec, state=0, extra=None, done=None, count=0, phase=0, speed=0.0, vel=None, pos=None, motion=0):
    """an enemy's work as enemy_spawn leaves it: the extra data at +0x94 (done, count, phase, the record's end and
    speed, the x speed to add); returns the work's address"""
    r = t.rng
    ex = bytearray(0x20)
    ex[0] = t.rng.choice((0, 1)) if extra is None else extra
    struct.pack_into('<H', ex, 2, count)
    struct.pack_into('<I', ex, 4, phase)
    struct.pack_into('<2I', ex, 8, rec + 0x38, rec + 0x18)
    struct.pack_into('<f', ex, 0x10, speed)
    addr = t.bytes(bytes(0x18))
    b = bytearray(0x94)
    b[0] = r.choice((0, 1)) if done is None else done
    struct.pack_into('<3f', b, 4, *(pos or (r.uniform(-30, 30), r.choice((-1, 1)) * r.uniform(0.1, 30), r.uniform(-30, 30))))
    struct.pack_into('<3f', b, 0x10, *(vel or (r.uniform(-3, 3), r.uniform(-1, 0.3), r.uniform(-1, 1))))
    struct.pack_into('<3i', b, 0x1C, t.u32(0, 0xFFFF), t.u32(0, 0xFFFF), t.u32(0, 0xFFFF))
    b[0x2A] = r.choice((0, 1, 2, 3))
    b[0x68] = r.choice((0, 1))
    b[0x69] = r.choice((0, 1, 2))
    b[0x6A] = state
    b[0x6B] = motion
    struct.pack_into('<f', b, 0x6C, r.choice((0.0, 0.0, r.uniform(0, 5))))
    struct.pack_into('<f', b, 0x70, r.uniform(0.2, 1.5))
    struct.pack_into('<3f', b, 0x74, *(r.uniform(-30, 30) for _ in range(3)))
    w = addr + 0x18
    struct.pack_into('<I', b, 0x90, w + 0x94)
    t.bytes(bytes(b) + bytes(ex))
    return w


def enemy_kind0(t):
    t.ret = 'r0'
    t.shallow = True
    k = _scenario('enemy_kind0', t)
    t.poke8(DAT_COUNT, t.rng.choice((0, 1, 1, 2, 3)))
    rec = _rec(t, 0)
    pos = (t.rng.uniform(-30, 30), 0.0, 1.0) if k % 4 == 0 else None
    return [_enemy(t, rec, count=t.rng.choice((0, 15, 16, 17, 20, 24, 28, 32, 33, 36, 200)), speed=t.rng.uniform(-0.2, 0.2),
                   vel=(t.rng.uniform(-3, 3), t.rng.choice((-0.5, -0.375, -0.2, 0.3)), 0.5), pos=pos,
                   done=1 if k % 4 == 0 else None)]


def enemy_kind0_init(t):
    t.ret = None
    t.shallow = True
    rec = _rec(t, 0, amp=0.0 if _scenario('enemy_kind0_init', t) % 3 == 0 else None)
    return [_enemy(t, rec)]


_CALLS = {}


def _scenario(name, t):
    """the number of this call of the test (0 for the first seed, 1 for the second ...): found from the run's seed,
    so a repeated run (each break of tools/mutate.py) gets the same numbers"""
    key = t.rng.getstate()[1][:4]
    seen = _CALLS.setdefault(name, [])
    if key not in seen:
        seen.append(key)
    return seen.index(key)


def enemy_kind1(t):
    """each state in turn, with the count at its edges, on each side"""
    t.ret = 'r0'
    t.shallow = True
    k = _scenario('enemy_kind1', t)
    # (state, count of the record, the extra's count as 'L-n' for n below the length, side)
    sc = ((0, 4, 16, 1), (0, 4, 17, -1), (0, 2, 3, 1), (1, 8, 72, 1), (1, 8, 72, -1), (1, 8, 'L-16', 1), (1, 8, 'L-16', -1),
          (1, 8, 'L', 1), (1, 8, 'L+1', -1), (1, 8, 80, -1), (1, 8, 'L-12', 1), (1, 3, 40, 1),
          (2, 4, 60, 1), (2, 4, 61, 1), (2, 4, 61, -1), (2, 4, 59, -1), (3, 4, 5, 1), (4, 4, 5, 1),
          (1, 12, 'L-16', 1), (1, 9, 100, -1), (2, 4, 70, -1), (3, 4, 0, 1), (1, 8, 72, 0), (2, 4, 61, 0),
          (3, 4, 5, 0))
    state, c, n, side = sc[k % len(sc)]
    tl = c * 16
    if isinstance(n, str):
        n = tl + (int(n[1:]) if n[1:] else 0)
    rec = _rec(t, 1, count=c)
    px = side * t.rng.uniform(1, 30)
    return [_enemy(t, rec, state=state, count=n, pos=(px, t.rng.uniform(-30, 30), 1.0))]


def enemy_kind1_init(t):
    t.ret = None
    t.shallow = True
    rec = _rec(t, 1)
    pos = (0.0, 5.0, 1.0) if _scenario('enemy_kind1_init', t) % 3 == 0 else None
    return [_enemy(t, rec, pos=pos)]


_EDGES = (0x2800, 0x2801, 0x3000, 0x3001, 0x4FFF, 0x5000, 0x57FF, 0x5800, 0x3FFF, 0x4000, 0xC000, 0xC001, 0x7FFF, 0x8000)


def enemy_kind2(t):
    """the first calls have the phase at the edges of the spans (no step), the rest are random"""
    t.ret = 'r0'
    t.shallow = True
    k = _scenario('enemy_kind2', t)
    if k < 2 * len(_EDGES):
        rec = _rec(t, 2, step=0, flag7=k % 2, amp=(1, -1)[k // 2 % 2] * 5.0)
        phase = _EDGES[k // 2]
    else:
        rec = _rec(t, 2, step=t.rng.choice((0, 1, 2, 3, 4, 7)))
        phase = t.rng.choice((t.u32(0, 0xFFFF), t.u32(0, 0xFFFFFFFF), 0x2000, 0x4FFF))
    return [_enemy(t, rec, count=4 * t.u32(0, 3) + t.rng.choice((0, 0, 0, 1)), phase=phase,
                   vel=(0, t.rng.choice((-0.5, -0.2, 0.1)), 0.5),
                   pos=(1.0, 0.0, 1.0) if k % 5 == 4 else None, done=1 if k % 5 == 4 else None)]


def enemy_kind2_init(t):
    t.ret = None
    t.shallow = True
    rec = _rec(t, 2, count=t.rng.choice((0, 0x20, 0x40, 0x41, 0x80, 0xC0, 0xC1, 0xFF, 7)))
    return [_enemy(t, rec)]


def enemy_spawn(t):
    """the game's enemy_create runs (task_create's memory is junk-filled, part_make stubbed); the kinds' inits are
    recorders (the init of the kind is called by its table)"""
    t.ret = 'r0'
    t.shallow = False
    c = _Calls(t)
    c.table(0x8C0E14A8, 3, 'p')
    rec = _rec(t, t.rng.choice((0, 1, 2)))
    e = _enemy(t, rec)
    c.replace(0x8C095284, 'pi', ret=e if t.rng.random() < 0.8 else 0, tag=9)
    return [rec]


def pod_step(t):
    t.ret = 'r0'
    t.shallow = True
    return _pod(t)


def _pod(t, step_extra=True):
    r = t.rng
    ex = bytearray(12)
    ex[0] = r.choice((0, 0, 1, 1, 2))
    ex[1] = r.choice((0, 1, 1, 2))
    ex[2] = r.choice((0, 1))
    ex[3] = r.choice((0, 1))
    struct.pack_into('<H', ex, 4, r.choice((0, 5, 20, 21, 30, 12)))
    struct.pack_into('<H', ex, 6, r.choice((0, 5, 20, 21, 12, 30)))
    struct.pack_into('<f', ex, 8, r.uniform(-0.3, 0.3))
    addr = t.bytes(bytes(0x18))
    b = bytearray(0x7C)
    b[0] = r.choice((0, 1))
    struct.pack_into('<3f', b, 4, *(r.uniform(-30, 30) for _ in range(3)))
    struct.pack_into('<3f', b, 0x10, r.choice((-1, 1, 0)) * r.uniform(0, 2), r.uniform(-1, 1), r.uniform(-1, 1))
    struct.pack_into('<3i', b, 0x1C, t.u32(0, 0xFFFF), t.u32(0, 0xFFFF), t.u32(0, 0xFFFF))
    b[0x2A] = r.choice((0, 1, 2, 3))
    w = addr + 0x18
    struct.pack_into('<I', b, 0x78, w + 0x7C)
    t.bytes(bytes(b) + bytes(ex))
    return [w] + ([w + 0x7C] if step_extra else [])


def pod_update_a(t):
    t.ret = 'r0'
    t.shallow = True
    return _pod(t, False)


def pod_update_b(t):
    t.ret = 'r0'
    t.shallow = True
    return _pod(t, False)


def pod_spawn(t):
    t.ret = 'r0'
    t.shallow = False
    c = _Calls(t)
    w = _pod(t, False)[0]
    ret = w if t.rng.random() < 0.8 else 0
    rec = _rec(t, t.rng.choice((0, 1, 2)), vx=0.0 if _scenario('pod_spawn', t) % 3 == 0 else None)
    c.replace(MAKER_A, 'pi', ret=ret, tag=1)
    c.replace(MAKER_B, 'pi', ret=ret, tag=2)
    return [rec]

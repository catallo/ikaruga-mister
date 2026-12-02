"""tests for match/src/stage4_arm.c (tools/difftest.py; match/GUIDE.md says how they are written). The arm's work is a
task's work with its header before it, and the part it grows from is a buffer with its floats poked (+0x44, +0x48) and
its matrix junk. Its matrix calls, its burst (stage4_arm_burst) and the part's limits run as the game's own; the stage
event, the sparks, the sounds, the task end, the model draw, the hit list, aim_turn_to, the wisps and the pieces are
recorders, which note their arguments (the arm's place and velocity by what they point at)."""
import struct

from model import _Calls

_CALLS = [0]

SIGS = {'kill_burst': 'fippi', 'kill_fx': 'ippiif', 'snd_shot_play': 'pi', 'stage_bar_set': 'p', 'task_end': 'p',
        'aim_turn_to': 'ipii>i', 'wisp_aim_a': 'fipi', 'piece_spawn': 'ippff', 'hit_list_add': 'ip',
        'obj_model_draw_nodes': 'iippp>i', 'task_create': 'ppii>p', 'model_nodes_open': 'i>p', 'obj_make': 'ppchhpp'}


def _a(name):
    from main import _addr
    return _addr(name)


def _next():
    """which of the 25 calls this is: 1 to 25"""
    _CALLS[0] += 1
    return _CALLS[0] % 25 + 1


def _f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def _before(target, step):
    """a float x such that x + step (as floats) is exactly target: a compare on the length after its step can be at its edge"""
    s = _f32(step)
    x = _f32(target - s)
    bits = struct.unpack('<I', struct.pack('<f', x))[0]
    for k in range(-3, 4):
        y = struct.unpack('<f', struct.pack('<I', bits + k))[0]
        if _f32(y + s) == target:
            return y
    return x


def _part(t, f44, f48):
    """a part's buffer (0x380 bytes of junk) with its two limits (+0x44, +0x48) set"""
    p = t.buf(0x380)
    t.pokef(p + 0x44, f44)
    t.pokef(p + 0x48, f48)
    return p


def _arm(t, part, flag, active, len_, timer=0, team=0x35, hp=8):
    """an arm's work (0x88 bytes) with its task header (0x18) before it: its fields the test sets, the rest junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x88))
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), 0.0)
    struct.pack_into('<3f', b, 0x10, t.rng.choice((-0.1, 0.1)), 0.0, 0.0)
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<H', b, 0x28 + 0x00, 0)
    b[0x28 + 2] = team
    struct.pack_into('<H', b, 0x28 + 8, hp)
    struct.pack_into('<I', b, 0x68, part)
    struct.pack_into('<I', b, 0x6C, t.buf(0x40))
    b[0x71] = flag
    b[0x72] = active
    struct.pack_into('<f', b, 0x74, len_)
    struct.pack_into('<h', b, 0x78, timer)
    struct.pack_into('<3f', b, 0x7C, t.rng.uniform(-200, 200), t.rng.uniform(-120, 20), 0.0)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def stage4_arm_burst(t):
    """the arm's velocity x turned about, its burst at its place and the sound: its place and velocity noted"""
    c = _Calls(t)
    c.replace(_a('kill_burst'), 'fippi', mem=[(2, 3, 0, 4), (1, 3, 0, 4)])
    c.replace(_a('snd_shot_play'), 'pi')
    arm = _arm(t, _part(t, 0.0, 0.0), _next() & 1, 0, t.rng.uniform(-60, 60))
    return [arm]


def stage4_arm_init(t):
    """its turn about Y from its angle (plus 0x8000, noted by a recorder), its aim point from the table by point_to_field
    (run as the game's own), z zero"""
    c = _Calls(t)
    c.replace(_a('njRotateY'), 'pi')
    arm = _arm(t, _part(t, 0.0, 0.0), 0, 0, 0.0)
    return [arm]


def stage4_arm_draw(t):
    """each side of the limit: flag 0 at 3 under the part's +0x48, flag set at 3 over its +0x44; the arm's place and
    its hit-list entry (when active) follow. The model's result, the hit list, the task end, the burst and the matrix stack's
    push and pop are recorders (the stack's pop, run on a stack it never pushed, does not come back in the game's code)."""
    c = _Calls(t)
    n = _next()
    c.replace(_a('obj_model_draw_nodes'), 'iippp>i', ret=n & 1)
    c.replace(_a('hit_list_add'), 'ip')
    c.replace(_a('task_end'), 'p')
    c.replace(_a('kill_burst'), 'fippi', mem=[(2, 3, 0, 4), (1, 3, 0, 4)])
    c.replace(_a('snd_shot_play'), 'pi')
    c.replace(_a('njPushMatrixEx'), '')
    c.replace(_a('njPopMatrixEx'), '')
    flag = (n >> 1) & 1
    active = (n >> 2) & 1
    edge = n % 5 == 0                   # the length exactly at the limit (a quarter's step: sums are exact)
    len_ = round(t.rng.uniform(-60, 60) * 4) / 4 if edge else t.rng.uniform(-60, 60)
    u = 0.0 if edge else t.rng.uniform(0, 20)
    burst = n % 3 == 0 and not edge     # the limit reached (the burst) or not
    if flag == 0:
        f44, f48 = t.rng.uniform(-60, 60), (len_ - 3 - u) if burst else (len_ + 3 + u)
    else:
        f44, f48 = (len_ + 3 + u) if burst else (len_ - 3 - u), t.rng.uniform(-60, 60)
    return [_arm(t, _part(t, f44, f48), flag, active, len_)]


def stage4_arm_update(t):
    """the hit points out (a burst and the end) or not; the flag both ways; the length below 5, from 5 to 49 and above 49
    (the shot part only in between), or exactly 5 or 49 after the step (the compares' edges); the timer at zero or counting
    down; the team's side bit both ways. The calls are arranged so that each in-range case meets each team and timer."""
    c = _Calls(t)
    n = _next()
    c.replace(_a('stage_bar_set'), 'p')
    c.replace(_a('kill_fx'), 'ippiif', mem=[(1, 3, 0, 4), (2, 3, 0, 4)])
    c.replace(_a('snd_shot_play'), 'pi')
    c.replace(_a('task_end'), 'p')
    c.replace(_a('aim_turn_to'), 'ipii>i', ret=t.rng.randint(0x80, 0x7FFF))
    c.replace(_a('wisp_aim_a'), 'fipi')
    c.replace(_a('piece_spawn'), 'ippff')
    hp = 0 if n % 6 == 0 else 8
    flag = (n >> 1) & 1
    if n % 8 == 0:                      # the length exactly 5 or 49 after its step (the compares' edges)
        len_ = _before((5.0, 49.0)[(n >> 3) & 1], 0.1 if flag == 0 else -0.1)
    else:
        len_ = (t.rng.uniform(-10, 4.9), t.rng.uniform(5.1, 48.9), t.rng.uniform(49.1, 70))[(n >> 2) % 3]
    part = _part(t, t.rng.uniform(-60, 60), t.rng.uniform(-60, 60))
    arm = _arm(t, part, flag, 0, len_, timer=(0, 3)[(n >> 1) & 1], team=(0x35, 0x36)[n & 1], hp=hp)
    return [arm]


def stage4_arm_make(t):
    """task_create gives the work (its header made with it) or 0 on alternate calls; the side and the flag (0 or 0x20,
    as the caller gives it) choose the team and which way it grows"""
    c = _Calls(t)
    n = _next()
    made = t.buf(0x18 + 0x88) + 0x18 if n % 3 else 0
    c.replace(_a('task_create'), 'ppii>p', ret=made)
    c.replace(_a('model_nodes_open'), 'i>p', ret=t.buf(0x40))
    c.replace(_a('obj_make'), 'ppchhpp')
    return [_part(t, 0.0, 0.0), (n >> 2) & 1, (0, 0x20)[(n >> 1) & 1]]

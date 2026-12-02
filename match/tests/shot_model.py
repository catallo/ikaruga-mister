"""tests for match/src/shot_model.c (tools/difftest.py; match/GUIDE.md says how they are written). The task maker,
model_nodes_open, model_nodes_close, part_make and the two sound stops are replaced by recorders (model.py's
_Calls) that note their arguments and give back what the test chooses; rand16 runs as the game's."""
import struct

from model import _Calls

TASK_CREATE, MODEL_NODES_OPEN, MODEL_NODES_CLOSE = 0x8C079314, 0x8C07AC60, 0x8C07ACD8
PART_MAKE, SND_SHOT_STOP, SND_MIDI_STOP = 0x8C093C3C, 0x8C07E328, 0x8C07DE1C
MODEL_DRAW = 0x8C07AB1C

UNREACHED = {}


def shot_model_end(t):
    c = _Calls(t)
    rng = t.rng
    c.replace(SND_SHOT_STOP, 'i')
    c.replace(SND_MIDI_STOP, 'i')
    c.replace(MODEL_NODES_CLOSE, 'p')
    w = bytearray(rng.getrandbits(8) for _ in range(0x180))
    struct.pack_into('<bb', w, 0x68, rng.choice((-1, 0, 1, 2, rng.randrange(-128, 128))), rng.choice((-1, 0, 3)))
    struct.pack_into('<I', w, 0x178, t.buf(0x40) if t.u32(0, 4) else 0)
    t.ret = None
    return [t.bytes(bytes(w))]


def shot_model_make(t):
    c = _Calls(t)
    rng = t.rng
    spec = bytearray(rng.getrandbits(8) for _ in range(0x40))
    spec[0x3F] = rng.choice((0, 1, 1, 2, 3, rng.getrandbits(8)))
    extra = rng.choice((0, 6, 0x28, 0x10))
    work = t.buf(0x200) if t.u32(0, 3) else 0        # three calls in four there is room
    c.replace(TASK_CREATE, 'ppii', work)
    c.replace(MODEL_NODES_OPEN, 'i', t.buf(0x100))
    c.replace(PART_MAKE, 'ppipp')
    t.ret = 'r0'
    return [t.bytes(bytes(spec)), extra]


STAGE_BAR_SET, BULLET_BURST_A, PIECE_BURST, CHAIN_ADD = 0x8C08FF98, 0x8C08BCE8, 0x8C0901B4, 0x8C082CA0
TASK_END_ADDR, SND_SHOT_PLAY, SND_SHOT_MOVE, MOTION_STEP = 0x8C079474, 0x8C07E1B0, 0x8C07E220, 0x8C07CC64
_SM = [0]


def _a(name):
    from main import _addr
    return _addr(name)


def shot_model_update(t):
    """a shot with a model's update, eight cases in turn: its burst (count zero: stage event, burst, chain, end and
    the one-shot), its places on its model (kind 0: the ring of 19 nodes, kind 1: one node, else none), its
    one-shot moved (port -1 or not), its motion, and its end when the update returns 1; the update is a recorder"""
    c = _Calls(t)
    rng = t.rng
    f = rng.uniform
    _SM[0] += 1
    case = _SM[0] % 8
    burst = case in (0, 5)
    kind = (0, 0, 1, 2, 0, 1, 1, 2)[case]
    hook_ret = 1 if case in (3, 4) else 0
    port = -1 if case in (2, 7) else 3
    c.replace(STAGE_BAR_SET, 'p', tag=1)
    c.replace(BULLET_BURST_A, 'pp', tag=2)
    c.replace(PIECE_BURST, 'fppifff', tag=3)
    c.replace(CHAIN_ADD, 'iip', tag=4)
    c.replace(TASK_END_ADDR, 'p', tag=5)
    c.replace(SND_SHOT_PLAY, 'pi', tag=6)
    c.replace(SND_SHOT_MOVE, 'cp', tag=7)
    c.replace(MOTION_STEP, 'iiipf', tag=8)
    c.replace(_a('njPushMatrixEx'), '', tag=9)
    c.replace(_a('njPopMatrixEx'), '', tag=10)
    c.replace(_a('njTranslate'), 'ifff', tag=11)
    c.replace(_a('njRotateZ'), 'ii', tag=12)
    c.replace(_a('njCalcPointEx'), 'pp', tag=13, put=[(1, [rng.getrandbits(32) for _ in range(3)])])
    hook = c.recorder('p', ret=hook_ret, tag=14)                 # the shot's update (+0x17C), answering hook_ret
    w = bytearray(rng.getrandbits(8) for _ in range(0x200))
    struct.pack_into('<3f', w, 4, f(-40, 40), f(-40, 40), f(-40, 40))
    struct.pack_into('<3f', w, 0x10, f(-2, 2), f(-2, 2), f(-2, 2))
    struct.pack_into('<i', w, 0x20, rng.randint(-0x8000, 0x8000))
    struct.pack_into('<f', w, 0x84, f(0, 1))
    w[0x2A] = rng.getrandbits(8)
    w[0x2B] = (rng.getrandbits(8) & 0xF7) | (8 if (_SM[0] // 8) % 2 else 0)   # the event's side bit, both ways
    struct.pack_into('<H', w, 0x30, 0 if burst else rng.randint(1, 500))
    w[0x68] = port & 0xFF
    w[0x6A] = kind
    struct.pack_into('<I', w, 0x17C, hook)
    t.ret = None
    return [t.bytes(bytes(w))]


def shot_node_draw(t):
    """the node's draw: model_draw (a recorder) with the flags from the spec's byte, zero or not"""
    c = _Calls(t)
    c.replace(MODEL_DRAW, 'ii', t.u32(0, 1))
    spec = bytearray(t.rng.getrandbits(8) for _ in range(8))
    if t.u32(0, 1):
        spec[0] = 0
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x80))
    struct.pack_into('<I', w, 0x78, t.bytes(bytes(spec)))
    t.ret = None
    return [t.bytes(bytes(w))]

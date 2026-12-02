"""tests for match/src/quad_arm_make.c (tools/difftest.py; match/GUIDE.md says how they are written). Makes a
four-armed object: task_create gives its work (junk, the same in both runs, or 0 when there is no memory), and
model_nodes_open gives the nodes (junk) and is noted with its argument. The work's fields and the nodes' before
routines are compared."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
MODEL_NODES_OPEN = 0x8C07AC60
MODEL_NODES_CLOSE = 0x8C07ACD8


def quad_arm_make(t):
    """the object made (or not, when task_create gives 0): its nodes are junk, its task header too"""
    calls = _Calls(t)
    nodes = t.bytes(bytes(t.rng.randrange(256) for _ in range(21 * 0x14)))
    calls.replace(MODEL_NODES_OPEN, 'i', nodes)
    work = t.bytes(bytes(t.rng.randrange(256) for _ in range(0x18 + 0xA8))) + 0x18
    calls.replace(TASK_CREATE, 'ppii>p', work if t.u32(0, 3) else 0)
    t.ret = None
    return []


# ---- quad_arm_update (8C0C838C): one call per case ----
import random

from common import ARENA

FRAME_RUN, RAND_SEED, STAGE_BYTE, CAM = 0x8C174E04, 0x8C174E90, 0x8C1E7D56, 0x8C1E7E90
A = dict(snd_midi_play=0x8C07DD44, snd_shot_play=0x8C07E1B0, fig8_make=0x8C0C7EB4, players_dec_26=0x8C08260C,
         task_end=0x8C079474, flash_create=0x8C08B98C)


def _cases():
    c = [(0, dict(timer=399)), (0, dict(timer=400)), (0, dict(timer=0xFFFF)), (0, dict(timer=0)), (0, dict(timer=401))]
    for t0 in (0, 100, 0x17D1, 0x17D2, 0x17D3, 0x1FD1, 0x1FD2, 0x1FD3, 0x27D1, 0x27D2, 0x27D3, 0x2FD1, 0x2FD2,
               0x2FD3, 0x3000, 0x3FD1, 0x3FD2, 0x3FD3, 0x5000, -0x100):
        for ph in (0, 1, 2, 3, 4, 5, 6, 7):
            c.append((1, dict(t0=t0, frame=ph)))
    for t0 in (0, 0x7F00 - 154 - 1, 0x7F00 - 154, 0x8000 - 154 - 1, 0x8000 - 154, 0x7000, 0x9000):
        for sb in (0, 1, 0x80):
            for port in (-1, 3):
                c.append((2, dict(t0=t0, sb=sb, port=port)))
    c += [(3, {}), (200, {}), (1, dict(t0=0x1000, frame=0, timer=0xFFFF)), (2, dict(t0=0, timer=77))]
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def quad_arm_update(t):
    """one case per call: the work's state, progress and timer set, the stage byte and frame counter poked; the sounds,
    fig8_make, players_dec_26, task_end and flash_create are recorders (the last notes the pos and vel it is given)"""
    t.ret = None
    i = _index(t, 'quad_arm_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke32(RAND_SEED, rng.getrandbits(32))
    t.poke32(FRAME_RUN, o.get('frame', rng.getrandbits(8)))
    t.poke8(STAGE_BYTE, o.get('sb', rng.choice((0, 0, 1, 0x80))))
    t.poke32(CAM, t.bytes(bytes(rng.getrandbits(8) for _ in range(0x20))))
    c = _Calls(t)
    c.replace(A['snd_midi_play'], 'ph', tag=1)
    c.replace(A['snd_shot_play'], 'ph', ret=rng.choice((0, 5, 7, 0xFF)), tag=2)
    c.replace(A['fig8_make'], 'c', tag=3)
    c.replace(A['players_dec_26'], '', tag=4)
    c.replace(A['task_end'], 'p', tag=5)
    c.replace(A['flash_create'], 'ib12b12iichfff', tag=6)
    b = bytearray(rng.getrandbits(8) for _ in range(0xA8))
    for off in range(0, 0x18, 4):
        struct.pack_into('<f', b, off, rng.uniform(-50.0, 50.0))
    struct.pack_into('<i', b, 0x18, rng.randint(-0x2000, 0x2000))
    b[0x1C] = o.get('port', rng.choice((0xFF, 3, 7))) & 0xFF
    b[0x1D] = state
    struct.pack_into('<H', b, 0x1E, o.get('timer', rng.randint(0, 0x300)))
    struct.pack_into('<i', b, 0x20, o.get('t0', rng.randint(0, 0x6000)))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


quad_arm_update.calls = len(CASES)


# ---- the three small routines quad_arm_make hands out ----
def _matrix_work(t):
    return t.bytes(bytes(t.rng.randrange(256) for _ in range(0xA8)))


def quad_arm_node1_matrix(t):
    """the current matrix (junk from the test's set-up, the same in both runs) into +0x24"""
    t.ret = None
    return [_matrix_work(t)]


def quad_arm_node20_matrix(t):
    t.ret = None
    return [_matrix_work(t)]


def quad_arm_end(t):
    """model_nodes_close (a recorder) gets the nodes at +0xA4"""
    calls = _Calls(t)
    calls.replace(MODEL_NODES_CLOSE, 'p')
    t.ret = None
    return [_matrix_work(t)]

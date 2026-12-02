"""tests for match/src/player_shot.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA

CAMERA = 0x8C1E7E90             # the camera's work (StageCam): +8 its dist (a float)

SIGS = {
    'njTranslate': 'ifff', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'sprite_draw_here_z': 'fiipi',
    'FUN_8c08a5e4': 'ip', 'FUN_8c08a84c': 'ip', 'FUN_8c08a394': 'piiipi',
    'task_end': 'p', 'hit_fx_create': 'ipii',
}


def _work(t, body):
    """a task's work (with its 0x18-byte header before it), the bytes given; returns its address"""
    return t.bytes(bytes(0x18) + body) + 0x18


def _camera(t):
    cam = t.buf(0x40)
    struct.pack_into('<f', t.mem, cam - ARENA + 8, t.rng.uniform(-200.0, 200.0))
    t.poke32(CAMERA, cam)


def shot_draw_q(t):
    t.shallow = True
    _camera(t)
    body = bytearray(0x64)
    case = t.u32(0, 3)              # 0: hit on player 1's side kind 2; 1: flying, kind 1; 2: at the end; 3: any
    body[0] = t.rng.randrange(256)
    body[1] = t.rng.choice((0, 1, 2, 3, 5, 0xFF)) if case == 3 else (2, 1, 1)[case % 3]
    body[2] = t.rng.choice((0, 1))
    body[3] = t.rng.choice((0, 0, 1)) if case in (1, 3) else 0
    body[4] = t.rng.choice((0, 1)) if case in (2, 3) else 0
    body[0x26] = t.rng.randrange(256)
    body[0x27] = (t.rng.choice((0x01, 0x10, 0x80, 0x90, 0x20)) if case == 0 else
                  t.rng.choice((0, 0, 0x80, 0x10, 0x90, 0x20, 0x01)) if case == 3 else 0)
    body[0x28] = t.rng.choice((0, 1, 0xFF))
    struct.pack_into('<3f', body, 0x0C, *[t.rng.uniform(-100, 100) for _ in range(3)])
    struct.pack_into('<f', body, 0x1C, t.rng.uniform(0, 3))
    struct.pack_into('<H', body, 0x24, t.rng.randrange(0x10000))
    return [_work(t, bytes(body))]

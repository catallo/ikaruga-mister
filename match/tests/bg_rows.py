"""tests for match/src/bg_rows.c (tools/difftest.py; match/GUIDE.md says how they are written). The update and the make run
the game's own task_end and task_create (deep). The draw is shallow: its matrix calls and its models are noted, and the
camera's depth is poked (the rows come from it, so the row at -16000 and the rows either side are reached)."""
import struct

SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'model_draw': 'ii'}
CAMERA_DEPTH, STAGE_15 = 0x8C1E7E80, 0x8C1E7D39


def bg_rows_update(t):
    """the update: ends the task when stage byte 0x15 is 1 (task_end, run as the game's); else nothing"""
    t.ret = None
    t.poke8(STAGE_15, t.rng.choice((0, 1, 1, 2, 0xFF)))
    w = bytes(t.rng.getrandbits(8) for _ in range(0x20))
    return [t.bytes(bytes(0x18) + w) + 0x18]


def bg_rows_draw(t):
    """the draw, shallow: the camera's depth picks the rows: below -16000 none is drawn at that row, exactly -16000 is
    the model 0 end, above it model 1 is drawn; the depth's three cases (and their rows) vary over the calls"""
    t.shallow = True
    t.ret = None
    r = t.rng
    z = r.choice([-16000.0, r.uniform(-17000, -15000), r.uniform(-16400, -15600), r.uniform(-15600, -14000)])
    t.pokef(CAMERA_DEPTH, z)
    return []


def bg_rows_make(t):
    """the make: the task (no work, list 0) with the rows' update and draw"""
    t.ret = None
    return []

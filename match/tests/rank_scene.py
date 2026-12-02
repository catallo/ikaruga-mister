"""tests for match/src/rank_scene.c (tools/difftest.py; match/GUIDE.md says how they are written). The light and the fog
are written to the game's memory and compared. The bank load, the camera, the model draw, the motion step, the fog calls
and the task's maker are shallow or recorders: noted with their arguments, with the return values the test chooses."""
import struct

from common import ARENA
from model import _Calls

TASK_CREATE = 0x8C079314
FOG_STATE_ADDR = 0x8C1E7E2C           # FOG_STATE (fog_lerp.h): stage_state_q +0x108
SIGS = {
    'njSetCamera': 'p', 'model_draw_motion': 'fiii', 'motion_step': 'iiipf>i', 'fog_range': 'ff', 'fog_color': 'iii',
    'fog_fade_set': 'f', 'rank_env_init': '', 'rank_view_update': 'p', 'rank_view_draw': 'p', 'bank_load_ex': 'ipip>i',
    'njPostMultiMatrix': 'ip', 'njUnitMatrix': 'i',
}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is, counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def rank_bank_load(t):
    """the bank's load with the async flag as given (the bank's name and table are the game's)"""
    t.shallow = True
    t.ret = 'r0'
    return [t.u32(0, 1)]


def rank_env_init(t):
    """no arguments: the light and fog are set (the fog's state at +0x108 junk first, so each byte the routine writes
    shows); the fog calls are noted"""
    t.shallow = True
    t.ret = None
    t.poke8(FOG_STATE_ADDR, t.rng.getrandbits(8))
    t.poke8(FOG_STATE_ADDR + 1, t.rng.getrandbits(8))
    t.poke8(FOG_STATE_ADDR + 2, t.rng.getrandbits(8))
    return []


def rank_view_draw(t):
    """the work: its frame (+4) a float, the model drawn at it: noted, not drawn"""
    t.shallow = True
    t.ret = None
    w = t.bytes(struct.pack('<2f', t.rng.uniform(-5, 5), t.rng.uniform(-50, 50)))
    return [w]


def rank_view_update(t):
    """the work's frame (+4) as a float: the motion steps (noted)"""
    t.shallow = True
    t.ret = None
    w = t.bytes(struct.pack('<2f', t.rng.uniform(-5, 5), t.rng.uniform(-50, 50)))
    return [w]


def rank_view_make(t):
    """the env (run as the game's: its fog calls set the state) and the task made (recorded; for one call in 5 the make
    gets nothing)"""
    n = _next('rank_view_make')
    buf = t.buf(8)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    t.ret = None
    return []

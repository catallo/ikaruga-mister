"""tests for match/src/mode04.c (tools/difftest.py; match/GUIDE.md says how they are written). The flags and the backup's
byte are poked over the 25 calls so each branch runs: the game's flag (skip the set), the attract and the demo's mode,
the remainder, and the else. The task's work (0x21C bytes) is a junk buffer that the recorded task_create returns (or
nothing, for one call in five). The bank, the camera, the view, the fades and the task's maker are recorders (_Calls):
they note their arguments and return what the test chooses; __l_mods runs as the game's. (A shallow test would give the
task a zeroed block from its stub instead of the buffer, where a zero written does not show.)"""
from model import _Calls

DAT_E0C, DAT_E08, DAT_E18, DAT_E44 = 0x8C174E0C, 0x8C174E08, 0x8C174E18, 0x8C174E44
G_ATTRACT, BACKUP_13, STAGE_18 = 0x8C174E48, 0x8C1E4057, 0x8C1E7D3C
TASK_CREATE = 0x8C079314
RANK_BANK_LOAD, STAGE_CAM_CREATE_Q = 0x8C0D3CDC, 0x8C08A138
RANK_VIEW_MAKE, FADE_SET, FADE_START = 0x8C0D4078, 0x8C07A3FC, 0x8C07A788
SIGS = {'__l_mods': 'ii>i'}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is, counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def mode04_handler(t):
    """the game's flag (one call in four set), the attract on or off, the second flag, the count, the backup's byte (3
    most often, 0 to 2 some), the stage's byte; the task made, or not for one call in five"""
    n = _next('mode04_handler')
    t.ret = 'r0'
    t.poke8(DAT_E0C, 1 if n % 4 == 3 else 0)
    t.poke8(DAT_E08, (n // 2) % 2)
    t.poke8(G_ATTRACT, (n // 3) % 2)
    t.poke8(DAT_E44, t.rng.getrandbits(8))
    t.poke8(BACKUP_13, (3, 3, 0, 1, 2, 3, 3)[n % 7])
    t.poke8(STAGE_18, t.rng.getrandbits(8))
    buf = t.buf(0x21C)
    c = _Calls(t)
    c.replace(RANK_BANK_LOAD, 'i', ret=0, tag=1)
    c.replace(STAGE_CAM_CREATE_Q, 'i', tag=2)
    c.replace(RANK_VIEW_MAKE, '', tag=3)
    c.replace(FADE_SET, 'iiii', tag=4)
    c.replace(FADE_START, 'iiiii', ret=0, tag=5)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=6)
    return []

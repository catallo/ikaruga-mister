"""tests for match/src/stage4_set.c (tools/difftest.py; match/GUIDE.md says how they are written). The events and the
draw's callees are shallow, with their arguments noted. The area task's update runs on a part and a work the test
makes: 25 calls over the part's two flags. Its maker's task_create is a recorder (a work or 0 on alternate calls), and
its boxes run deep. The part's draw runs on a part whose two flags and frame are poked; the part's init is shallow."""
import struct

from model import _Calls

_CALLS = [0]

SIGS = {
    'stage_events_create': 'p', 'area_add': 'pp', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslateEx': 'p', 'njGetMatrix': 'p', 'njRotateY': 'pi', 'njSetMatrix': 'ip',
    'model_draw_nodes_motion': 'fiippi>i', 'model_draw': 'ii', 'FUN_8c0bc660': 'pii', 'FUN_8c0bca74': 'pii',
    'task_create': 'ppii>p',
}


def _next():
    """which of the 25 calls this is: 0 to 24, each once in a run of 25"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _a(name):
    from main import _addr
    return _addr(name)


def _part(t):
    """a part (0x380 bytes of junk) with a float place, the frame at +0x34 and its flags poked by the caller"""
    p = t.buf(0x380)
    t.pokef(p + 0x34, t.rng.uniform(-50.0, 50.0))
    return p


def stage4_events_a(t):
    t.shallow = True
    return []


def stage4_events_b(t):
    t.shallow = True
    return []


def stage4_events_c(t):
    t.shallow = True
    return []


def stage4_area_update(t):
    """the work's header is junk (the task's); the part's flags at +0x2D and +0x2E: clear, set alone, both set"""
    t.shallow = True
    n = _next()
    on, hit = ((0, 0), (0, 1), (1, 0), (1, 1))[n % 4]
    p = _part(t)
    t.poke8(p + 0x2D, on)
    t.poke8(p + 0x2E, hit)
    body = bytearray(t.rng.getrandbits(8) for _ in range(0x58))
    struct.pack_into('<I', body, 0, p)
    return [t.bytes(bytes(0x18) + bytes(body)) + 0x18]


def stage4_area_make(t):
    """task_create gives the work (0x58 bytes of junk) or 0 on alternate calls; the boxes are set from the tables"""
    c = _Calls(t)
    n = _next()
    c.replace(_a('task_create'), 'ppii>p', ret=t.buf(0x58) if n % 2 else 0)
    t.shallow = False
    return [_part(t)]


def stage4_part_turn_matrix(t):
    t.shallow = True
    return [_part(t)]


def stage4_part_draw(t):
    """the draw's four cases: the two flags at +0x3D and +0x3E, each clear and set (the frame and the nodes are junk)"""
    t.shallow = True
    n = _next()
    p = _part(t)
    t.poke8(p + 0x3D, n & 1)
    t.poke8(p + 0x3E, (n >> 1) & 1)
    return [p]


def stage4_part_init(t):
    t.shallow = True
    return [_part(t)]

"""tests for match/src/burst_ctl.c (tools/difftest.py; match/GUIDE.md says how they are written). Deep: the burst's
spoke shot (FUN_8c0a8a20, another file) is a recorder that notes the sixteen words it is given; watch_count and
task_create are recorders that answer what the test chooses; rand16 and task_end run as the game's code."""
import struct

from model import _Calls as _Base

SIGS = {'task_create': 'ppii>p', 'watch_count': 'i>i', 'FUN_8c0a8a20': 'p'}
RAND_SEED = 0x8C174E90          # rand16's state: poked, so each call turns the spokes by another angle


def _a(name):
    from main import _addr
    return _addr(name)


def _calls(t, watch=0, made=0, spoke=True):
    """the callees that are recorders: watch_count answers `watch`, task_create answers `made`, and the spoke's shot
    notes its sixteen words"""
    c = _Base(t)
    c.replace(_a('watch_count'), 'i', ret=watch, tag=1)
    c.replace(_a('task_create'), 'ppii', ret=made, tag=2)
    if spoke:
        c.replace(_a('FUN_8c0a8a20'), '-', tag=3, mem=[(0, 16, 0, 4)])
    return c


def _tmpl(t):
    return t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))


def burst_ring_spawn(t):
    """a burst: the template copied, twelve spokes with their angle bytes; the spoke shot is noted each time"""
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    _calls(t)
    t.ret = 'r0'
    return [_tmpl(t)]


_CALLS = [0]


def _next():
    """which of the 25 calls this is, so each case comes up whatever the random numbers"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def burst_ctl_update(t):
    """a controller's work: its state (0 to 3), bursts so far (0 to 6, so the last-five end is run), its frame
    (past 900 ends it), its timer around the 75 frames, and its template; watch slot 0 empty or not"""
    n = _next()
    _calls(t, watch=(0, 1)[n % 2])
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x48))
    struct.pack_into('<BBHHxx', b, 0, (0, 1, 2, 3, 1, 2)[n % 6], (0, 1, 2, 3, 4, 5, 6)[n % 7],
                     (0, 100, 900, 901, 920)[n % 5], (0, 73, 74, 75, 80)[n % 5])
    b[8:8 + 0x40] = bytes(t.rng.getrandbits(8) for _ in range(0x40))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def burst_ctl_make(t):
    """makes a controller: task_create is a recorder that answers a made work (its room of 0x48 after the header)
    or 0; the template is copied into the work"""
    made = 0
    if t.u32(0, 1):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x48))
        made = t.bytes(bytes(b)) + 0x18
    _calls(t, made=made, spoke=False)
    t.ret = 'r0'
    return [_tmpl(t)]

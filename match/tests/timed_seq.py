"""tests for match/src/timed_seq.c (tools/difftest.py; match/GUIDE.md says how they are written). A sequence's records
call a recorder each event (noting the record's arg); task_end is a recorder; the timers, holds and the walk along the
records are the game's own code running in both runs."""
import struct

from model import _Calls

FRAME_TIME = 0x8C200DF4            # DAT_8c200df4: the frame's time (outside the program image: poked)


def _a(name):
    from main import _addr
    return _addr(name)


def _seq_case(t, n_recs):
    """a sequence: its state, timers and records (n_recs of 0x4C: flags, hold, period, the recorder, an arg)"""
    c = _Calls(t)
    fn = c.recorder('p', 0, tag=3)
    f = t.rng.uniform
    recs = bytearray()
    for i in range(n_recs):
        flags = t.rng.getrandbits(1) | (0x80 if i == n_recs - 1 else 0)
        rec = bytearray(t.rng.getrandbits(8) for _ in range(0x4C))
        rec[0] = flags
        rec[1] = t.rng.choice((0, 0, 1, 2))
        struct.pack_into('<f', rec, 4, f(0.5, 2.0))
        struct.pack_into('<I', rec, 8, fn)
        struct.pack_into('<f', rec, 0x10, f(-3, 3))
        recs += rec
    base = t.bytes(bytes(recs))
    return c, base


def timed_seq_step(t):
    """a sequence: state 0 (made) or running, its timers, the records' flags and holds"""
    n_recs = t.u32(1, 3)
    c, base = _seq_case(t, n_recs)
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    state = (0, 1, 1, 1, 2)[t.u32(0, 4)]
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x10))
    w[1] = state
    w[2] = t.rng.choice((0, 0, 1))
    ta, tb = (0.0, 0.0) if t.u32(0, 2) == 0 else (t.rng.uniform(0, 3), t.rng.uniform(0, 3))   # 0: no event: the tail runs
    struct.pack_into('<ffI', w, 4, ta, tb, base + 0x4C * t.u32(0, n_recs - 1))
    c.replace(_a('task_end'), 'p', 0, tag=2)
    t.ret = None
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def timed_seq_make(t):
    """a sequence made on a record (made, or not when there is no room)"""
    _c, base = _seq_case(t, 1)
    t.ret = None
    return [t.u32(0, 255), base]

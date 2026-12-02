"""tests for match/src/fork_step.c (tools/difftest.py; match/GUIDE.md says how they are written). The fork's work is a
family B part (0x7C bytes, junk) with its link (12 bytes) at +0x78; its parent is a control task's work with its header
(0x18 bytes, the dying byte at +1) before it. The stage's section and flags are poked. Nothing is called."""
import struct

from common import ARENA

STAGE_SECTION = 0x8C1E7D24 + 0x15    # stage_state_q.section
STAGE_FLAG6 = 0x8C1E7D24 + 0x2C      # stage_state_q.flags[6]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


_CALLS = [0]


def fork_step(t):
    t.ret = 'r0'
    k = _next()
    # the parent: none on k % 5 == 0; else a control task whose header's dying byte is set on k % 3 == 0
    if k % 5 == 0:
        parent = 0
    else:
        hdr = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
        hdr[1] = 1 if k % 3 == 0 else 0
        parent = t.bytes(bytes(hdr) + bytes(t.rng.getrandbits(8) for _ in range(0x88))) + 0x18
    t.poke8(STAGE_SECTION, 2 if k % 7 == 3 else t.rng.choice((0, 1, 3)))
    t.poke8(STAGE_FLAG6, 4 if k % 2 == 0 else 0)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    w[0] = 1 if k % 3 == 2 else 0                       # culled
    struct.pack_into('<3f', w, 4, t.rng.uniform(-30, 30), -50.0 if k % 4 == 3 or k % 8 == 7 else t.rng.uniform(-60, 10), 0.0)
    struct.pack_into('<3f', w, 0x10, t.rng.uniform(-3, 3), t.rng.uniform(-1, 1), 0.0)
    w[0x69] = t.rng.getrandbits(8)                      # flags: bit 1 is the hit list's
    link = bytearray(t.rng.getrandbits(8) for _ in range(12))
    struct.pack_into('<H', link, 0, 17 + k % 4 if k % 6 == 4 else t.rng.randint(0, 16))
    link[2] = 1 if k % 4 == 1 else 0                    # the flag the step sets
    link[3] = 255 if k % 8 == 7 else t.rng.randint(0, 3)  # 255: the bounce count wraps to 0
    struct.pack_into('<I', link, 8, parent)
    struct.pack_into('<I', w, 0x78, t.bytes(bytes(link)))
    return [t.bytes(bytes(w))]

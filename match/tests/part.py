"""tests for match/src/part.c (tools/difftest.py; match/GUIDE.md says how they are written). All shallow: the callees
that draw or burst or sound are noted with what they were given; the callers' routines in a part's work are code
blobs (model.py's _Calls) that note the call and answer 0 or 1; the model draws' answers are chosen so the draw
goes both ways."""
import struct

from common import ARENA
from model import _Calls as _Base

CAM = 0x8C1E7E90
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'motion_step': 'iiipf>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'ifff', 'njRotateX': 'ii', 'njRotateY': 'ii', 'njRotateZ': 'ii',
    'obj_model_draw_motion': 'fiipi>i', 'obj_model_draw_nodes_motion': 'fiipppi>i', 'hit_list_add': 'ip',
    'stage_bar_set': 'p', 'kill_fx': 'ippifi', 'snd_shot_play': 'pi>i', 'sprite_draw_3d': 'iib8i>i',
    'rand_f': '>f', 'rand16': '>i', 'part_make': 'ppiii', 'model_nodes_open': 'i>p', 'model_nodes_close': 'p',
}
NODE_DRAW = 0x8C042CDA


class _Calls(_Base):
    """model.py's _Calls, whose recorders can also note `stack` words from the caller's stack (kill_fx's last argument)"""

    def recorder(self, sig='', ret=0, tag=0, mem=(), put=(), stack=0):
        code = [('lit', 1, self.cell), 0x6012, 0xE200 | tag & 0x7F, 0x2022, 0x7004]
        ni = nf = 0
        for k in sig:
            if k == 'f':
                code += [0xF00A | (4 + nf) << 4, 0x7004]
                nf += 1
            else:
                code += [0x2002 | (4 + ni) << 4, 0x7004]
                ni += 1
        for i in range(stack):
            code += [0x52F0 | i, 0x2022, 0x7004]            # mov.l @(i,r15),r2; mov.l r2,@r0; add #4,r0
        for arg, words, off, step in mem:
            code += [0x6303 | (4 + arg) << 4]
            if off:
                code += [0x7300 | off]
            for _ in range(words):
                code += [0x6232, 0x2022, 0x7004, 0x7300 | step]
        code += [0x2102]
        if ret > 0x7F:
            code += [('lit', 0, ret), 0x000B, 0x0009]
        else:
            code += [0x000B, 0xE000 | ret]
        if len(code) % 2:
            code.append(0x0009)
        lits, out = [], []
        for i, c in enumerate(code):
            if isinstance(c, tuple):
                at = len(code) * 2 + 4 * len(lits)
                lits.append(c[2])
                c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
            out.append(c)
        return self.t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))

    def replace(self, addr, sig='', ret=0, tag=0, mem=(), put=(), stack=0):
        rec = self.recorder(sig, ret, tag, mem, put, stack)
        jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
        for i, x in enumerate(jump + struct.pack('<I', rec)):
            self.t.poke8(addr + i, x)


def _cam(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def _work(t, n, fields):
    """a part's work after a task header: random bytes, then fields [(offset, format, value)]"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    f = t.rng.uniform
    struct.pack_into('<3f', b, 4, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<3f', b, 0x10, f(-3, 3), f(-3, 3), f(-1, 1))
    struct.pack_into('<3i', b, 0x1C, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                     t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<f', b, 0x6C, f(0, 6))
    for off, fmt, v in fields:
        struct.pack_into(fmt, b, off, v)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _a(name):
    from main import _addr
    return _addr(name)


def _hit(t, hp):
    """hit object fields: kind +0x28, team +0x2A, hp +0x30"""
    return [(0x28, '<H', t.u32(0, 0xFFFF)), (0x2A, '<B', t.u32(0, 255)), (0x30, '<H', hp)]


def _draw_calls(t, model, nodes=False):
    """the draw's callees become recorders; the model draw answers 0 (drawn) or not"""
    c = _Calls(t)
    c.replace(_a('njPushMatrixEx'), '', tag=1)
    c.replace(_a('njPopMatrixEx'), '', tag=2)
    c.replace(_a('njTranslate'), 'ifff', tag=3)
    c.replace(_a('njRotateX'), 'ii', tag=4)
    c.replace(_a('njRotateY'), 'ii', tag=5)
    c.replace(_a('njRotateZ'), 'ii', tag=6)
    c.replace(_a(model), 'fiiii', ret=t.rng.choice((0, 0, 1, 2)), tag=7)
    c.replace(_a('hit_list_add'), 'ii', tag=8)
    c.replace(_a('sprite_draw_3d'), 'iiii', tag=9, mem=[(2, 2, 0, 4)])
    return c


def part_a_draw(t):
    _cam(t)
    _draw_calls(t, 'obj_model_draw_nodes_motion')
    return [_work(t, 0x7C, _hit(t, 5) + [(0x69, '<B', t.rng.choice((0, 0, 1, 2, 3))), (0x70, '<I', t.buf(0x40))])]


def part_b_draw(t):
    _cam(t)
    _draw_calls(t, 'obj_model_draw_motion')
    return [_work(t, 0x7C, _hit(t, 5) + [(0x69, '<B', t.rng.choice((0, 1, 2, 0xFF, 4)))])]


def part_c_draw(t):
    _cam(t)
    _draw_calls(t, 'obj_model_draw_motion')
    return [_work(t, 0x78, _hit(t, 5))]


def _update_calls(t):
    """the update's callees become recorders (kill_fx's last argument, on the stack, is not noted)"""
    c = _Calls(t)
    c.replace(_a('stage_bar_set'), 'i', tag=1)
    c.replace(_a('kill_fx'), 'iiiif', tag=2, stack=1)
    c.replace(_a('snd_shot_play'), 'ii', tag=3)
    c.replace(_a('motion_step'), 'iiiif', tag=4)
    return c


def _step(t, c):
    """the caller's step routine: answers 0 or 1 (a recorder: the task is not ended or is)"""
    return c.recorder('i', ret=t.rng.choice((0, 0, 1)), tag=5)


def part_a_update(t):
    c = _update_calls(t)
    return [_work(t, 0x7C, _hit(t, t.rng.choice((0, 0, 1, 7))) +
                  [(0x69, '<B', t.rng.choice((0, 1, 2, 0xFF))), (0x74, '<I', _step(t, c))])]


def part_a_end(t):
    c = _Calls(t)
    c.replace(_a('model_nodes_close'), 'i', tag=1)
    return [_work(t, 0x7C, [(0x70, '<I', t.buf(0x40))])]


def part_b_update(t):
    c = _update_calls(t)
    hook = c.recorder('i', tag=6) if t.u32(0, 1) else 0
    return [_work(t, 0x7C, _hit(t, t.rng.choice((0, 0, 1, 7))) +
                  [(0x69, '<B', t.rng.choice((0, 4, 8, 12, 0xFF, 3))), (0x70, '<I', hook), (0x74, '<I', _step(t, c))])]


def part_c_update(t):
    c = _update_calls(t)
    return [_work(t, 0x78, _hit(t, t.rng.choice((0, 0, 1, 7))) +
                  [(0x69, '<B', t.u32(0, 255)), (0x6A, '<B', t.u32(0, 255)), (0x6B, '<B', t.rng.choice((0, 4, 0xFF, 3))),
                   (0x70, '<I', _step(t, c))])]


def _make(t):
    t.shallow = True
    t.ret = 'r0'
    return [t.buf(0x3C), t.u32(0, 0x30)]


def part_a_make(t):
    return _make(t)


def part_b_make(t):
    return _make(t)


def part_c_make(t):
    return _make(t)

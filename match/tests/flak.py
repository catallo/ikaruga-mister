"""tests for match/src/flak.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CAM = 0x8C1E7E90
NJ_UNIT, DEBRIS_CREATE, PIECE_SPAWN, POLAR_POINT = 0x8C05D20C, 0x8C090EF4, 0x8C08C4F4, 0x8C0796E0
NJ_PUSH, NJ_POP, NJ_TRANSLATE, NJ_ROTATE_X, NJ_ROTATE_Y, NJ_ROTATE_Z, NJ_TRANSLATE_EX, NJ_CALC_POINT = (
    0x8C05A460, 0x8C05A2DC, 0x8C05D18C, 0x8C05A9A0, 0x8C05AA34, 0x8C05AAD0, 0x8C05D1F4, 0x8C03C5E4)
SIGS = {'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'model_draw': 'ii>i', 'njCalcPointEx': 'pp',
        'njTranslateEx': 'p', 'njRotateZ': 'pi', 'njUnitMatrix': 'p', 'polar_point': 'fip', 'debris_create': 'ipp',
        'piece_spawn': 'ippff', 'task_end': 'p'}


def _work(t, n, fields=()):
    """a task's work: its 0x18-byte header before it, then n bytes of junk with the fields (offset, format, values);
    returns the work's address"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def flak_draw(t):
    # shallow: the matrix calls and the model are noted; the camera's distance is read (less from the z)
    t.shallow = True
    t.ret = None
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    f = t.rng.uniform
    w = _work(t, 0x3C, [(0x20, '<i', (t.rng.randint(-0x8000, 0x8000),)),
                        (0x24, '<3f', (f(-30, 30), f(-30, 30), f(-30, 30))),
                        (8, '<I', (t.u32(0, 0xFFFFFFFF),))])
    return [w]


def _fakes(t):
    """the matrix calls, the points they give back (the same ones each call) and the debris and piece makers are
    recorders (noted, not run)"""
    c = _Calls(t)
    for tag, (addr, sig) in enumerate((
            (NJ_PUSH, ''), (NJ_POP, ''), (NJ_TRANSLATE, 'pfff'), (NJ_ROTATE_X, 'pi'), (NJ_ROTATE_Y, 'pi'),
            (NJ_ROTATE_Z, 'pi'), (NJ_TRANSLATE_EX, 'p'), (NJ_UNIT, 'p'))):
        c.replace(addr, sig, 0, tag + 1)
    f = t.rng.uniform
    words = [struct.unpack('<I', struct.pack('<f', f(-5, 5)))[0] for _ in range(3)]
    c.replace(NJ_CALC_POINT, 'pp', 0, 9, put=((1, words),))
    words = [struct.unpack('<I', struct.pack('<f', f(-0.5, 0.5)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fip', 0, 10, put=((1, words),))
    c.replace(DEBRIS_CREATE, 'ipp', 0, 11, mem=((1, 3, 0, 4), (2, 3, 0, 4)))
    c.replace(PIECE_SPAWN, 'ippff', 0, 12, mem=((1, 3, 0, 4),))
    return c


def flak_place(t):
    # the matrix calls are recorders (noted, not run); njCalcPointEx gives back a point (the same one each call)
    _fakes(t)
    f = t.rng.uniform
    par = _work(t, 0x40, [(4, '<2f', (f(-30, 30), f(-30, 30))), (0x20, '<i', (t.rng.randint(-0x8000, 0x8000),))])
    return [_work(t, 0x3C, [(0xC, '<I', (par,)), (0x10, '<3f', (f(-1, 1), f(-1, 1), f(-1, 1))),
                            (0x1C, '<i', (t.rng.randint(-0x400, 0x400),)),
                            (0x24, '<3f', (f(-5, 5), f(-5, 5), f(-5, 5)))])]


def flak_update(t):
    # the parent's task ended or not; the frame against the mask; the height above -37.5 or not
    _fakes(t)
    f = t.rng.uniform
    par = _work(t, 0x40, [(0x10, '<2f', (f(-3, 3), f(-3, 3))), (0x20, '<i', (t.rng.randint(-0x8000, 0x8000),))])
    t.poke8(par - 0x17, t.rng.choice((0, 0, 1)))
    w = _work(t, 0x3C, [(0, '<B', (t.rng.choice((0, 1)),)),
                        (2, '<H', (t.rng.choice((0, 0, 1, 2, 3, 0x10, 0xFF)),)),
                        (4, '<H', (t.rng.choice((0, 0, 1, 2, 0xFFFF, 0x0F)),)),
                        (0xC, '<I', (par,)),
                        (0x1C, '<i', (t.rng.randint(-0x400, 0x400),)),
                        (0x20, '<i', (t.rng.randint(-0x8000, 0x8000),)),
                        (0x30, '<3f', (f(-5, 5), f(-5, 5), f(-5, 5))),
                        (0x34, '<f', (t.rng.choice((-40.0, -37.5, -37.4, 0.0, 30.0, -37.6)),))])
    return [w]


def flak_make(t):
    # the owner and the kind (the table's row) and the flag and mask
    _fakes(t)
    return [t.u32(0, 0xFFFFFFFF), t.rng.choice((0, 1, 0x0E, 0x20, t.u32(0, 255))), t.rng.choice((0, 1)),
            t.rng.choice((0, 0xFFFF, 0x0F, 7))]

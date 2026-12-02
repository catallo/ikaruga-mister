"""tests for match/src/lbeam.c (tools/difftest.py; match/GUIDE.md says how they are written). The matrix routines of the
SDK cannot run here (they work through a register the machine does not have), so they are replaced by recorders (model.py's
_Calls): what they were given is logged and compared. njCalcPointEx is replaced by a few instructions that give the
point (x0 + a * y, y0 + b * y) of the one it was given, which is what the matrix would have made of it."""
import math
import struct

from common import ARENA
from main import _addr
from model import _Calls

CAM, SHIPS, FRAME_RUN = 0x8C1E7E90, 0x8C1E7E88, 0x8C174E04
AREA_ENTRIES, AREA_COUNT = 0x8C1FF7D8, 0x8C1FFDD8

# lbeam_reach's step starts at 1.0 and is halved: never negative, so `step > 0 ? step : -step` never takes -step
UNREACHED = {'lbeam_reach': 'the step is always positive: 8C092E0C and 8C092E0E (the -step of the absolute value) never run'}


def _calls(t, room=0x2400):
    c = _Calls(t)
    c.cell = t.words([t.buf(room)])                 # a longer log than _Calls' own
    return c


def _jump(t, addr, target):
    """the routine at addr becomes a jump to target (as _Calls.replace does)"""
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', target)):
        t.poke8(addr + i, x)


def _calc_point(t, x0, y0, a, b):
    """njCalcPointEx(ps, pd) becomes: pd = (x0 + a * ps.y, y0 + b * ps.y, 0 as it was)"""
    code = [0x7404, 0xF048, 0xD100, 0xF119, 0xF219, 0xF319, 0xF519, 0xF102, 0xF202, 0xF130, 0xF250, 0xF51A,
            0x7504, 0xF52A, 0x000B, 0x0009]
    # mov.l @(disp,pc),r1 at word 2: the pool is at byte 32
    code[2] = 0xD100 | (32 - ((2 * 2 + 4) & ~3)) // 4
    blob = bytearray(struct.pack('<16H', *code))
    at = t.bytes(bytes(blob) + struct.pack('<I', 0) + struct.pack('<4f', a, b, x0, y0))
    t.poke32(at + 32, at + 36)
    _jump(t, _addr('njCalcPointEx'), at)


def _words(*xs):
    return [struct.unpack('<I', struct.pack('<f', x))[0] for x in xs]


def _cam(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def _ships(t):
    for i in range(2):
        t.poke32(SHIPS + 4 * i, t.bytes(struct.pack('<32f', *[t.rng.uniform(-30, 30) for _ in range(32)])))


def _beam(t, **kw):
    """a beam's work (0x138 bytes after a 0x18-byte task header) made from random values; kw sets fields.
    Returns its address."""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x138))
    pos = t.floats(3, -20.0, 20.0)
    ang = t.words([t.rng.randint(-0x8000, 0x8000) & 0xFFFFFFFF])
    f = dict(side=t.u32(0, 3), probe=t.rng.choice((0, 0, 0, 3, 0x83, 0x90)), alpha=t.rng.choice((0xFF, 0xFF, 0x30, 0x7F, 0x80, 0xC0)),
             anim=t.u32(0, 255), mode=t.rng.choice((0, 0, 1, 2)), drawn=t.u32(0, 255),
             fade=t.rng.choice((0xFF, 0xFF, 10, 50, 0x7F, 120, 0x90, 0xE0, 0x80)), player=t.rng.choice((0, 1, -1)),
             width=t.rng.choice((-1.0, 0.0, 2.0, 4.0, 6.0, 9.0)), angle2=t.rng.randint(-0x8000, 0x8000),
             length=t.rng.uniform(0.0, 60.0), v_off=t.rng.uniform(-1, 1), glow=t.rng.choice((0.0, 0.7, 3.0)),
             scale=t.rng.choice((1.0, 0.5, 1.5)))
    patch = kw.pop('patch', ())
    f.update(kw)
    b[0], b[1], b[4], b[6], b[7], b[8], b[9] = (f['side'], f['probe'], f['alpha'], f['anim'], f['mode'], f['drawn'],
                                                f['fade'])
    b[10] = f['player'] & 0xFF
    struct.pack_into('<f', b, 0x10, f['width'])
    struct.pack_into('<i', b, 0x14, f['angle2'])
    struct.pack_into('<f', b, 0x1C, f['length'])
    struct.pack_into('<f', b, 0x20, f['v_off'])
    struct.pack_into('<II', b, 0x28, pos, ang)
    struct.pack_into('<ff', b, 0x30, f['glow'], f['scale'])
    for off, fmt, v in patch:
        struct.pack_into(fmt, b, off, v)
    hdr = bytearray(0x18)
    hdr[1] = f.get('dying', 0)
    return t.bytes(bytes(hdr) + bytes(b)) + 0x18


def _beam_probe_calls(t, c, d):
    c.replace(_addr('power_add'), 'ii', tag=1)
    c.replace(_addr('player_hit_set'), 'iff', tag=2)
    c.replace(_addr('polar_point'), 'fi-', tag=3, put=((1, _words(d[0], d[1], 0.0)),))
    c.replace(_addr('njPushMatrixEx'), '', tag=4)
    c.replace(_addr('njPopMatrixEx'), '', tag=5)
    c.replace(_addr('njTranslateEx'), '-', tag=6, mem=[(0, 3, 0, 4)])
    c.replace(_addr('njRotateZ'), 'ii', tag=7)


def _area_at(t, i, cx, cy):
    """area i of the list: a small square about (cx, cy), the one the area probe finds a point in"""
    s = 0.2
    verts = t.bytes(struct.pack('<8f', -s, -s, s, -s, s, s, -s, s))
    area = t.bytes(struct.pack('<HH', 0, 4) + struct.pack('<4f', -0.5, -0.5, 0.5, 0.5) + struct.pack('<I', verts))
    t.poke32(AREA_ENTRIES + 12 * i, struct.unpack('<I', struct.pack('<f', cx))[0])
    t.poke32(AREA_ENTRIES + 12 * i + 4, struct.unpack('<I', struct.pack('<f', cy))[0])
    t.poke32(AREA_ENTRIES + 12 * i + 8, area)


def _probe(t, pos, hp, flag, beam, tt, step, frame):
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x5C))
    b[0] = frame
    struct.pack_into('<3f', b, 4, *pos)
    struct.pack_into('<H', b, 0x18, hp)
    b[0x13] = flag
    struct.pack_into('<I', b, 0x50, beam)
    struct.pack_into('<ff', b, 0x54, tt, step)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def lbeam_probe_draw(t):
    _cam(t)
    c = _calls(t)
    c.replace(_addr('njPushMatrixEx'), '', tag=1)
    c.replace(_addr('njPopMatrixEx'), '', tag=2)
    c.replace(_addr('njTranslate'), 'ifff', tag=3)
    c.replace(_addr('hit_list_add'), 'ii', tag=4, mem=[(1, 4, 0, 4)])
    n = t.u32(0, 3)
    probe = (0, 4, 0x84, 0x20)[n]
    frame = t.rng.choice((0, 3, 4, 5, 0x20, 0x21, 0x7F, 0x80, 0xFF))
    beam = _beam(t, probe=probe, alpha=t.rng.choice((0xFF, 0xFF, 0xFE, 0)))
    return [_probe(t, (t.rng.uniform(-20, 20), t.rng.uniform(-30, 30), t.rng.uniform(-3, 3)), t.u32(0, 3), t.u32(0, 255), beam,
                   t.rng.uniform(0, 30), 1.0, frame)]


def lbeam_probe_update(t):
    _cam(t)
    t.poke8(AREA_COUNT, 0)
    c = _calls(t)
    d = (t.rng.choice((-1, 1)) * t.rng.uniform(0.5, 1.5), t.rng.choice((-1, 1)) * t.rng.uniform(0.5, 1.5))
    _beam_probe_calls(t, c, d)
    c.replace(_addr('njCalcPointEx'), '--', tag=8, mem=[(0, 3, 0, 4)], put=((1, _words(t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 0.0)),))
    px, py = t.rng.uniform(-20, 20), t.rng.uniform(-30, 30)
    scen = t.rng.choice((0, 0, 0, 0, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6, 6, 7))
    flag = t.rng.choice((0, 8, 0xF7, 0xFF, 0x18))
    hp = 0 if scen == 2 else t.u32(1, 0xFFFF)
    tt, step = t.rng.uniform(0, 30), t.rng.uniform(0.2, 2.0)
    beam = _beam(t, dying=1 if scen == 1 else t.rng.choice((0, 0)), length=t.rng.choice((tt - 5.0, tt + 5.0)))
    if scen == 7:
        px, py = t.rng.choice(((32.5, 0.0), (-32.5, 0.0), (0.0, 42.5), (0.0, -42.5)))
    if scen == 0:
        px, py = t.rng.choice(((-33.0, 0.0), (33.0, 0.0), (0.0, -43.0), (0.0, 43.0), (32.4, 42.4), (-32.4, -42.4)))
    n = 0
    if scen == 3:
        _area_at(t, 0, px, py)
        n = 1
    elif scen == 4:
        _area_at(t, 0, px + d[0], py + d[1])
        n = 1
    elif scen == 5:
        _area_at(t, 1, px - d[0], py - d[1])
        _area_at(t, 0, px + 9, py + 9)
        n = 2
    t.poke8(AREA_COUNT, n)
    return [_probe(t, (px, py, t.rng.uniform(-3, 3)), hp, flag, beam, tt, step, t.u32(0, 255))]


def lbeam_probe_create(t):
    return [t.f(0.2, 3.0), _beam(t), t.u32(0, 255)]


def lbeam_reach(t):
    _ships(t)
    c = _calls(t)
    c.replace(_addr('njPushMatrixEx'), '', tag=1)
    c.replace(_addr('njPopMatrixEx'), '', tag=2)
    c.replace(_addr('njUnitMatrix'), 'i', tag=3)
    c.replace(_addr('njTranslate'), 'ifff', tag=4)
    c.replace(_addr('njRotateZ'), 'ii', tag=5)
    a = t.rng.uniform(0, 2 * math.pi)
    _calc_point(t, t.rng.uniform(-9, 9), t.rng.uniform(-9, 9), -math.sin(a), math.cos(a))
    t.ret = 'fr0'
    return [t.f(-20.0, 60.0), t.u32(0, 1), t.u32(0, 0xFFFF), t.floats(2, -30, 30)]


def lbeam_reach_none(t):
    t.ret = 'fr0'
    return [t.f(-20.0, 60.0), t.u32(0, 0xFFFF), t.floats(2, -30, 30)]


def lbeam_draw(t):
    _cam(t)
    _ships(t)
    t.poke32(FRAME_RUN, t.u32(0, 255))
    c = _calls(t, 0x6000)
    c.replace(_addr('njPushMatrixEx'), '', tag=1)
    c.replace(_addr('njPopMatrixEx'), '', tag=2)
    c.replace(_addr('njUnitMatrix'), 'i', tag=3)
    c.replace(_addr('njTranslate'), 'ifff', tag=4)
    c.replace(_addr('njTranslateEx'), '-', tag=5, mem=[(0, 3, 0, 4)])
    c.replace(_addr('njRotateZ'), 'ii', tag=6)
    c.replace(_addr('njScale'), 'ifff', tag=7)
    c.replace(_addr('njGetMatrix'), 'i', tag=8)
    c.replace(_addr('njTextureClampMode'), 'i', tag=9)
    c.replace(_addr('draw_blend'), 'i', tag=10)
    c.replace(_addr('sprite_tex'), 'ii', tag=11)
    c.replace(_addr('njDrawTexture3DExStart'), 'i', tag=12)
    c.replace(_addr('njDrawTexture3DExSetData'), 'ii', tag=13, mem=[(0, 24, 0, 4)])
    c.replace(_addr('njDrawPolygon3DExEnd'), '', tag=14)
    c.replace(_addr('njDrawLineExStart'), 'fii', tag=15)
    c.replace(_addr('njDrawLine3DExSetStrip'), '-i', tag=16, mem=[(0, 6, 0, 4)])
    c.replace(_addr('njDrawLineExEnd'), '', tag=17)
    c.replace(_addr('sprite_draw_here_z'), 'fii-i', tag=18, mem=[(2, 2, 0, 4)])
    c.replace(_addr('translation_rot'), '-', tag=19,
              put=((0, _words(*t.rng.choice(((0.0, 0.0), (33.0, 0.0), (-33.0, 0.0), (5.0, 43.0), (5.0, -43.0), (10.0, 10.0),
                                             (32.5, 0.0), (-32.5, 0.0), (0.0, 42.5), (0.0, -42.5), (-32.5, 0.0), (0.0, 42.5), (0.0, 42.5), (0.0, 42.5), (32.5, 0.0), (0.0, -42.5),
                                             (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))))) + _words(0.0)),))
    a = t.rng.uniform(0, 2 * math.pi)
    _calc_point(t, t.rng.uniform(-9, 9), t.rng.uniform(-9, 9), -math.sin(a), math.cos(a))
    return [_beam(t)]


def lbeam_update(t):
    t.poke32(FRAME_RUN, t.rng.choice((1, 3, 5, 7, 255, 2)))
    c = _calls(t, 0x6000)
    d = (t.rng.uniform(-3, 3), t.rng.uniform(-3, 3))
    c.replace(_addr('polar_point'), 'fi-', tag=3, put=((1, _words(d[0], d[1])),))
    c.replace(_addr('sparks_burst_q'), 'iiiiffff', tag=9, mem=[(1, 2, 0, 4)])
    phase = t.rng.choice((0, 0, 0, 0, 0, 1, 1, 2, 2, 3))
    owner = t.bytes(bytes(0x20)) + 0x18          # the owner's task header, then its work
    hdr = t.bytes(bytes(0x20))
    t.mem[hdr - ARENA + 1] = t.rng.choice((0, 0, 0, 0, 0, 0, 1))
    owner = hdr + 0x18
    state = t.bytes(bytes([t.rng.choice((0, 0, 0x7F, 0x80))]))
    age = t.rng.choice((0, 1, 31, 40, 300, 100))
    grow = t.rng.choice((3, 20, 3, 20, 40, 100, 255))
    alpha = t.rng.choice((0xFF, 0xFF, 0xFF, 20, 17, 16, 5, 0x40))
    patch = [(0x18, '<I', state), (0x24, '<I', owner), (2, 'B', phase), (3, 'B', grow), (0xB, 'B', t.rng.choice((0, 0, 0, 1, 0xFE))),
             (0xC, '<H', age)]
    spark = t.rng.choice((0, 1, 1))
    if spark:
        t.poke32(FRAME_RUN, 1)
        alpha = 0xFF
    beam = _beam(t, patch=patch, alpha=alpha, drawn=t.rng.choice((2, 2, 1)) if spark else t.rng.choice((1, 2, 2, 2, 0, 5)), anim=t.rng.choice((0, 0x80, 0x10, 0x90) if spark else (0, 0, 0x10, 0x80, 0x90, 7, 8, 0xFF, 0x21)),
                 fade=t.rng.choice((0xFF, 0, 10, 0xFD)), width=t.rng.choice((12.0, 9.0, 8.0, 7.5, 0.1, 0.0, -1.0)),
                 v_off=t.rng.choice((0.9, 0.5, 0.0, 0.875)), glow=t.rng.choice((0.0, 1.0, 5.0)), mode=t.rng.choice((0, 1, 3)),
                 side=t.u32(0, 3))
    return [beam]

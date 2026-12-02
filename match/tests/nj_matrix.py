"""tests for match/src/nj_matrix.c (tools/difftest.py; match/GUIDE.md says how they are written).

Two pieces of the SH-4's state are not in the harness: the XMTRX (the XF bank that ftrv multiplies by) and GBR (the
matrix stack's words are at GBR+0x180..0x188). difftest starts every run with GBR 0 and the XMTRX zero, and compares
neither. So this file's tests set both through a wrapper of sh4.CPU.call (a test sets _state, and the wrapper applies
it to the game's run and to ours, then writes the XMTRX at the end to XMTRX_DUMP, where the compare sees it). The
wrapper does nothing for any other test: it acts only between a test's setup and the end of our run."""
import sh4

GBR_AREA = 0x8CDE0000       # the GBR block: the stack words at +0x180 (base), +0x184 (top), +0x188 (limit)
XMTRX_DUMP = 0x8CDF0000     # the XMTRX at the end of the run (16 words)
OURS = 0x8CE00000           # where difftest lays our routine (the run of ours is the last of a seed)

_state = {'on': False, 'xf': [0] * 16}
_orig_call = sh4.CPU.call


def _call(self, addr, *args, limit=2_000_000):
    if not _state['on']:
        return _orig_call(self, addr, *args, limit=limit)
    self.gbr = GBR_AREA
    self.xf = list(_state['xf'])
    ret = _orig_call(self, addr, *args, limit=limit)
    for i, bits in enumerate(self.xf):
        self.w32(XMTRX_DUMP + 4 * i, bits)
    if addr == OURS:
        _state['on'] = False
    return ret


sh4.CPU.call = _call


def _xmtrx(t):
    """the XMTRX of this seed: 16 random floats, the same in both runs"""
    _state['on'] = True
    _state['xf'] = [sh4.f2b(t.rng.uniform(-50.0, 50.0)) for _ in range(16)]


def _angle(t):
    """an angle: often 0, else any (the low 16 bits are the angle; the high bits are junk FPUL does not read)"""
    return t.rng.choice((0, 0, t.rng.randrange(-65536, 65536), t.rng.getrandbits(32)))


def _stack(t):
    """the matrix stack in a 0x400-byte block: the base at its start, the top k slots up and the limit L slots up
    (k and L from 0 to 5: the top at the base is an empty stack, the top at the limit a full one)"""
    base = t.buf(0x400)
    top = base + 64 * t.rng.randrange(0, 6)
    limit = base + 64 * t.rng.randrange(0, 6)
    t.poke32(GBR_AREA + 0x180, base)
    t.poke32(GBR_AREA + 0x184, top)
    t.poke32(GBR_AREA + 0x188, limit)
    return base, top, limit


def njInitMatrix(t):
    """the stack from a buffer at each offset from its 32-byte boundary: 0, 1 and 31 always (the rounding up to 32
    is what they test), the rest random"""
    _xmtrx(t)
    n = t.rng.randrange(1, 5)
    buf = t.buf(0x400) + t.rng.choice((0, 1, 31, t.rng.randrange(0, 0x20)))
    return [buf, n]


def njUnitMatrix(t):
    _xmtrx(t)
    return [0 if t.rng.random() < 0.5 else t.buf(64)]


def njGetMatrix(t):
    _xmtrx(t)
    return [t.buf(64)]


def njSetMatrix(t):
    _xmtrx(t)
    md = 0 if t.rng.random() < 0.5 else t.buf(64)
    return [md, t.floats(16)]


def njScale(t):
    _xmtrx(t)
    m = 0 if t.rng.random() < 0.5 else t.floats(16)
    return [m, t.f(-4.0, 4.0), t.f(-4.0, 4.0), t.f(-4.0, 4.0)]


def njScaleEx(t):
    _xmtrx(t)
    return [t.floats(3, -4.0, 4.0)]


def njTranslate(t):
    _xmtrx(t)
    m = 0 if t.rng.random() < 0.5 else t.floats(16)
    return [m, t.f(-300.0, 300.0), t.f(-300.0, 300.0), t.f(-300.0, 300.0)]


def njTranslateEx(t):
    _xmtrx(t)
    return [t.floats(3, -300.0, 300.0)]


def njRotateX(t):
    _xmtrx(t)
    m = 0 if t.rng.random() < 0.5 else t.floats(16)
    return [m, _angle(t)]


def njRotateY(t):
    _xmtrx(t)
    m = 0 if t.rng.random() < 0.5 else t.floats(16)
    return [m, _angle(t)]


def njRotateZ(t):
    _xmtrx(t)
    m = 0 if t.rng.random() < 0.5 else t.floats(16)
    return [m, _angle(t)]


def njRotateEx(t):
    _xmtrx(t)
    ang = t.words([_angle(t), _angle(t), _angle(t)])
    return [ang, t.rng.choice((-2, -1, 0, 1, 2, 3))]


def njCalcPointEx(t):
    _xmtrx(t)
    return [t.floats(3, -300.0, 300.0), t.buf(12)]


def njPushMatrixEx(t):
    _xmtrx(t)
    _stack(t)
    t.ret = 'r0'
    return []


def njPopMatrixEx(t):
    _xmtrx(t)
    _stack(t)
    t.ret = 'r0'
    return []


def njUnitRotPortion(t):
    _xmtrx(t)
    return [0 if t.rng.random() < 0.5 else t.floats(16)]


def njPostMultiMatrix(t):
    _xmtrx(t)
    md = 0 if t.rng.random() < 0.5 else t.floats(16, -4.0, 4.0)
    return [md, t.floats(16, -4.0, 4.0)]


def njQuaternionEx(t):
    _xmtrx(t)
    return [t.floats(4, -1.0, 1.0)]


def njQuaternionEx2(t):
    _xmtrx(t)
    return [t.f(-1.0, 1.0), t.floats(3, -1.0, 1.0)]

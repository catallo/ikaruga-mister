"""tests for match/src/nj_misc2.c (tools/difftest.py; match/GUIDE.md says how they are written). The stores run deep. The
drawing (njCnkDrawShapeMotion, the camera's look-at, njRotateZCameraEx, njSetPerspective, the logo's motion FUN_8c058bdc)
and Kamui (the callbacks, kmUnloadDevice) are noted with their arguments and not run. The camera FUN_8c058d14 builds
is a local of the routine: it is compared as 'stack' (where a local sits is the compiler's affair), so its fields are
not compared by the callees' notes."""
import struct

M = 0xFFFFFFFF
NJ_IN_FRAME, NJ_INITED = 0x8C0DA6F4, 0x8C0DA6F0

COUNTS = {}

SIGS = {
    'njCnkDrawShapeMotion': 'pppffp',
    'njCameraExLookAt': 'b32b12b12',
    'njRotateZCameraEx': 'i',
    'njSetPerspective': 'i',
    'FUN_8c058bdc': 'fb32pp', 'njSetCamera': 'p',
    'kmSetEORCallback': 'pp', 'kmSetEndOfVertexCallback': 'pp', 'kmSetHSyncCallback': 'pp',
    'kmUnloadDevice': '', 'njRender': '',
}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def njSetConstantAttr(t):
    return [t.u32(0, M), t.u32(0, M)]


def njSetConstantMaterial(t):
    return [t.buf(16)]


def njSetShapeList(t):
    return [t.buf(0x10)]


def njInitShape(t):
    """sizes from none to 1 KB (negative sizes would loop for a day: the game's loop runs size >> 4 times)"""
    size = (0, 15, 16, 0x40, 0x100, 0x3F0, 0x400)[_k('njInitShape') % 7]
    return [t.buf(0x400), size]


def njCnkEasyDrawShapeMotion(t):
    t.shallow = True
    return [t.buf(0x40), t.buf(0x40), t.buf(0x40), t.f(0.0, 100.0)]


def njSetCamera(t):
    """a camera: its position, vector, roll and angle (a type 2 camera takes the vector as its centre)"""
    t.shallow = True
    k = _k('njSetCamera')
    vals = [t.rng.uniform(-100.0, 100.0) for _ in range(6)]
    typ = (2, 0, 1, 3)[k % 4]
    roll = t.rng.randint(-32768, 32767)
    ang = t.rng.randint(-32768, 32767)
    return [t.bytes(struct.pack('<6fhhI', *vals, roll, ang, typ))]


def FUN_8c058d14(t):
    """the logo's object: a type word at +0x1C (0, 1 or 2), the rest junk; the table is junk"""
    k = _k('FUN_8c058d14')
    t.shallow = True
    data = bytearray(t.rng.randrange(256) for _ in range(0x20))
    struct.pack_into('<I', data, 0x1C, (2, 0, 1)[k % 3])
    return [t.bytes(bytes(data)), t.buf(0x20), t.f(-50.0, 50.0)]


def njExitSystem(t):
    t.shallow = True
    k = _k('njExitSystem')
    t.poke32(NJ_IN_FRAME, (1, 0, 2)[k % 3])
    t.poke32(NJ_INITED, t.rng.getrandbits(32))
    return []

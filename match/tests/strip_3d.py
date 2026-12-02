"""tests for match/src/strip_3d.c (tools/difftest.py; match/GUIDE.md says how they are written). The strip's work (its
header before it) has its count at +4 (signed), its flags at +7 and its vertices at +0xB0; the draw is shallow: the blend,
the texture and the Ninja draw calls are noted with their arguments (sprite_tex returns a buffer)."""
import struct

SIGS = {'draw_blend': 'i', 'sprite_tex': 'ii>p', 'njDrawTexture3DExStart': 'i', 'njDrawTexture3DExSetData': 'pi',
        'njDrawTexture3DExEnd': ''}
_CALLS = {}
COUNTS = (0, 1, 2, 3, 5, 15, 16, 17, 40, -1, -3, 1)


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def strip_3d_draw(t):
    """the count of quads (0 to 40, or negative: the draw is skipped) and the flags' bit 2 (colour 0 or 1)"""
    t.shallow = True
    t.ret = None
    n = _next('strip_3d_draw')
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xB0 + 0x20))
    b[4] = COUNTS[n % len(COUNTS)] & 0xFF if n % 4 else t.rng.randrange(256)
    b[7] = (b[7] & ~2) | (2 if (n // 2) % 2 else 0)
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]

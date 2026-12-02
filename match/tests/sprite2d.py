"""tests for match/src/sprite2d.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

BANKS = 0x8C1E3C44                      # the banks, 0x40 bytes each; +0x30 a bank's sprite sets
QUAD_MAKERS = 0x8C0DDA4C                # the 16 quad makers
NJ_SCREEN = 0x8C11EB08                  # Ninja's _nj_screen_: +8 cx, +0xC cy, +0x1C ax, +0x20 ay
COLOR_A, COLOR_B = 0x8C0DD998, 0x8C0DD99C

# Sega's routines that sprite_draw_pos and text_draw call, and draw_blend (address, arguments noted).
# The vertices given to njDrawTexture2DExSetData are on the routine's stack, which a shallow test does not
# compare; so these tests run deep, with each of these replaced, in both runs, by a few instructions that write
# its arguments (for SetData the count and every vertex) to a log in the test's memory, which is compared.
DRAW_CALLS = {
    'draw_blend': (0x8C07AFB0, 1), 'njSetTexture': (0x8C05D06E, 1), 'njSetTextureNum': (0x8C05D080, 1),
    'njDrawTexture2DExStart': (0x8C056C44, 1), 'njDrawTexture2DExSetData': (0x8C056C98, 'vtx'),
    'njDrawTexture2DExEnd': (0x8C056C72, 0),
}


def _words(ws):
    return b''.join(struct.pack('<H', w) for w in ws)


def _poke(t, addr, data):
    for i, b in enumerate(data):
        t.poke8(addr + i, b)


def _record(t, calls):
    """replaces each routine of calls {name: (address, number of integer arguments or 'vtx')} by a recorder"""
    log = t.buf(0x3000)
    cell = t.words([log])
    for tag, (name, (addr, kind)) in enumerate(sorted(calls.items()), 1):
        if kind == 'vtx':           # (vertices, count): the tag, the count, then 6 words a vertex
            code = [0, 0x6102, 0xE200 | tag, 0x2122, 0x1151, 0x7108, 0x6253, 0x4200, 0x325C, 0x4200,
                    0x6346, 0x2132, 0x7104, 0x4210, 0x8BFA, 0x2012, 0x000B, 0x0009]
        else:                       # the tag, then r4 and r5 as far as they are arguments
            code = [0, 0x6102, 0xE200 | tag, 0x2122] + [0x1141, 0x1152][:kind] + \
                   [0x7100 | 4 * (1 + kind), 0x2012, 0x000B, 0x0009]
        if len(code) % 2:
            code.append(0x0009)
        code[0] = 0xD000 | (len(code) * 2 - 4) // 4          # mov.l literal,r0: the log's cell
        rec = t.bytes(_words(code) + struct.pack('<I', cell))
        # at the routine: mov.l literal,r0; jmp @r0; nop; the recorder's address
        jump = [0xD001, 0x402B, 0x0009] + ([0x0009] if addr % 4 == 0 else [])
        _poke(t, addr, _words(jump) + struct.pack('<I', rec))


def _pos(t):
    """a position: x, y, z and a scale"""
    return t.bytes(struct.pack('<5f', t.rng.uniform(0.0, 640.0), t.rng.uniform(0.0, 480.0), t.rng.uniform(1.0, 2.0),
                               t.rng.uniform(0.25, 4.0), t.rng.uniform(0.25, 4.0)))


def _angle(t):
    return t.rng.choice((0, 0, t.rng.randrange(0x10000), t.rng.randrange(-0x8000, 0x8000) & 0xFFFFFFFF))


def _quad(t):
    """a sprite's four corners: x, y, z, u, v, colour"""
    return b''.join(struct.pack('<5fI', t.rng.uniform(-64.0, 64.0), t.rng.uniform(-64.0, 64.0), 0.0, t.rng.random(),
                                t.rng.random(), 0xFFFFFFFF) for _ in range(4))


def _screen(t):
    t.pokef(NJ_SCREEN + 8, t.rng.choice((320.0, t.rng.uniform(200.0, 400.0))))
    t.pokef(NJ_SCREEN + 0xC, t.rng.choice((240.0, t.rng.uniform(100.0, 300.0))))
    t.pokef(NJ_SCREEN + 0x1C, t.rng.choice((1.0, t.rng.uniform(0.5, 2.0))))
    t.pokef(NJ_SCREEN + 0x20, t.rng.choice((1.0, t.rng.uniform(0.5, 2.0))))


def sprite_quad_plain_scaled(t):
    return [_pos(t), _angle(t), t.bytes(_quad(t)), t.buf(0x60), t.rng.getrandbits(32)]


def sprite_draw_pos(t):
    """a bank with sprite sets in memory, so that the sprite's quad is found as in the game; the quad makers are
    the game's (they return 0), and on some calls a routine that returns 1 in their place: nothing is drawn"""
    r = t.rng
    t.ret = 'r0'
    _record(t, DRAW_CALLS)
    _screen(t)
    t.poke32(COLOR_A, r.getrandbits(32))
    t.poke32(COLOR_B, r.getrandbits(32))
    bank, nsets, nspr = r.randrange(4), r.randrange(1, 4), r.randrange(1, 5)
    sets = []
    for _ in range(nsets):
        quads = t.bytes(b''.join(_quad(t) for _ in range(nspr)))
        sets += [r.randrange(0x40), t.words([r.getrandbits(32), quads])]
    t.poke32(BANKS + 0x40 * bank + 0x30, t.words(sets))
    if r.randrange(4) == 0:
        nothing = t.bytes(_words([0x000B, 0xE001]))         # rts; mov #1,r0
        for i in range(16):
            t.poke32(QUAD_MAKERS + 4 * i, nothing)
    flags = r.randrange(16) | r.randrange(4) << 24 | r.choice((0, 0x4000000)) | r.choice((0, 0x800000)) | \
        r.randrange(0x40) << 16 | r.randrange(4) << 28 | r.choice((0, 0x80000000, 0x40000000, 0x100))
    return [flags, bank << 16 | r.randrange(nsets) << 8 | r.randrange(nspr), _pos(t), _angle(t)]

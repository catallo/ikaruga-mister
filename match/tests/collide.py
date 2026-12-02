"""tests for match/src/collide.c (tools/difftest.py; match/GUIDE.md says how they are written). The hit records
(200, 0x20 bytes each, at 8C1FDED8) and the lists of hit nodes per side are the game's own globals, poked here."""
import struct

from common import ARENA

REC = 0x8C1FDED8                     # hit record i at REC + 0x20 * i
HEAD, TAIL = 0x8C1E7EA8, 0x8C1E7EAC  # list k's head at HEAD + 8k, tail at TAIL + 8k
# the second checks of the two lists' heads (8C08A934, 8C08A956) repeat the checks made just before the loops
# (8C08A910..A928): the heads are not null there, so these cannot be taken
UNREACHED = {'hit_check': 'the lists\' heads are tested before the loops (8C08A910..A928): the repeat tests at '
                          '8C08A934 and 8C08A956 are never taken'}
from model import _Calls

SIGS = {
    'task_create': 'ppii>p', 'area_clear': '', 'collide_init': '', 'hits_create': '', 'hit_clear_flags': '',
    'hit_check': 'ii', 'snd_shot_play': 'pi>i', 'score_add': 'ii', 'njCollisionCheckSS': 'pp>i',
    'place_fx_request': 'ip', 'hit_pair': 'pp>i', 'hit_respond': 'ciipp' + 'pp',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njGetTranslation': 'pp',
    'obj_places': 'ipp>i',
}
NODE_NEXT, PLACE_NEXT = 0x8C1F5ED0, 0x8C1FDED4     # hit_node_next, hit_place_next (pointers)
CAM = 0x8C1E7E90
FX_KIND, FX_POS = 0x8C1E7E98, 0x8C1E7E9C
LAST_REC = 0x8C0E0420


def _work(t):
    """a task's work: its 0x18-byte header (dying byte at +1) before it; returns the work's address"""
    b = bytearray(0x18 + 0x40)
    b[1] = t.u32(0, 1)
    return t.bytes(bytes(b)) + 0x18


def _obj(t, kind=None, team=None, flag=None):
    b = bytearray(0x10)
    struct.pack_into('<H', b, 0, kind if kind is not None else t.rng.choice((0, 0, 0x80, 0x40, 0x81)))
    b[2] = team if team is not None else t.rng.choice((0, 1, 2, 3, 5))
    b[3] = flag if flag is not None else t.u32(0, 1)
    return t.bytes(bytes(b))


def _rec(t, i, used=None, flag=None, cost=None, obj=True):
    """record i: its fields poked (a random entity and object unless obj is False)"""
    a = REC + 0x20 * i
    t.poke8(a, t.u32(0, 1) if used is None else used)
    t.poke8(a + 1, t.u32(0, 1) if flag is None else flag)
    t.poke8(a + 2, t.rng.getrandbits(8) if cost is None else cost)
    t.poke8(a + 3, t.rng.getrandbits(8))
    t.poke32(a + 0x0C, _work(t))
    for k in range(3):
        t.poke32(a + 0x10 + 4 * k, t.rng.getrandbits(32))
    if obj:
        t.poke32(a + 0x1C, _obj(t))


def hit_bump(t):
    _rec(t, 0)
    i = t.rng.randint(0, 199)
    _rec(t, i)
    return [i, t.u32(0, 3)]


def hit_drop(t):
    _rec(t, 0)
    i = t.rng.randint(0, 199)
    _rec(t, i)
    return [i, t.u32(0, 3)]


def hit_pos(t):
    t.ret = 'r0'
    i = t.rng.randint(0, 199)
    _rec(t, i)
    return [i]


def hit_live(t):
    t.ret = 'r0'
    i = t.rng.randint(0, 199)
    _rec(t, i, used=t.u32(0, 1), flag=t.u32(0, 1), obj=True)
    return [i]


def hit_used(t):
    t.ret = 'r0'
    i = t.rng.randint(0, 199)
    _rec(t, i)
    return [i]


def hit_new(t):
    t.ret = 'r0'
    """the records: mostly free, sometimes all taken (0xFF)"""
    full = t.u32(0, 3) == 0
    for i in range(200):
        _rec(t, i, used=1 if full else (1 if t.rng.random() < 0.8 else 0), obj=False)
    return [_work(t)]


def hit_sweep(t):
    for i in range(200):
        _rec(t, i, used=1 if t.rng.random() < 0.7 else 0, obj=False)
    _rec(t, 200, used=1, obj=False)          # past the 200: the loop must not reach it
    return [_work(t)]


def hits_create(t):
    t.shallow = True
    for i in range(200):
        _rec(t, i, used=t.u32(0, 1), obj=False)
    _rec(t, 200, used=1, obj=False)          # past the 200: not cleared
    return []


def hit_clear_flags(t):
    for k in range(6):                       # side 5 is past the five: its list (the pool) must not be read
        head = 0
        for _ in range(t.rng.choice((0, 1, 2, 3))):
            n = t.bytes(bytes(0x1C))
            o = n - ARENA
            t.mem[o:o + 4] = struct.pack('<I', _obj(t))           # the node's object
            t.mem[o + 0x18:o + 0x1C] = struct.pack('<I', head)    # its next
            head = n
        t.poke32(HEAD + 8 * k, head)
    return []


def collide_init(t):
    for k in range(6):
        t.poke32(HEAD + 8 * k, t.rng.getrandbits(32))
        t.poke32(TAIL + 8 * k, t.rng.getrandbits(32))
    return []


def place_fx_request(t):
    t.poke8(0x8C1E7E98, t.rng.choice((0, 1, 2, 3)))
    t.poke32(0x8C1E7E9C, t.rng.getrandbits(32))
    t.poke32(0x8C1E7EA0, t.rng.getrandbits(32))
    return [t.u32(0, 3), t.bytes(struct.pack('<2I', t.rng.getrandbits(32), t.rng.getrandbits(32)))]


def box_fit(t):
    """a box (0x18 bytes) over n points, n of them 0 to 5 (the first point is read even for 0); zeros of both
    signs among them (an equal value must keep the same bits)"""
    n = t.rng.choice((0, 1, 2, 3, 5))
    vals = [t.rng.choice((0.0, -0.0, t.rng.uniform(-50, 50))) for _ in range(2 * max(n, 1))]
    pts = t.bytes(struct.pack('<%df' % len(vals), *vals))
    return [t.bytes(struct.pack('<HHffffI', 0, n, 0.0, 0.0, 0.0, 0.0, pts))]


# ---- the object's lists and nodes (for hit_list_add, hit_respond, hit_pair, hit_check, hit_nearest) ----

def _sphere(t, r_lo=0.0, r_hi=60.0):
    """a place (x, y, z, radius) in memory: a centre near the origin"""
    return t.bytes(struct.pack('<4f', t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), t.rng.uniform(-40, 40),
                               t.rng.uniform(r_lo, r_hi)))


def _pspheres(t, k=4):
    """k places in a row (a part list's places are 0x10 apart)"""
    b = bytearray()
    for _ in range(k):
        b += struct.pack('<4f', t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), t.rng.uniform(-40, 40),
                         t.rng.uniform(0, 60))
    return t.bytes(bytes(b))


def _parts(t, n, any_kind=False):
    """a list of n parts (kinds 0 and 1: the table's step of 4 words for both; any_kind adds 2 and 3, for the
    routines that do not walk places), the last one with bit 7. Returns its address (0 for none)"""
    if n == 0:
        return 0
    b = bytearray()
    for i in range(n):
        k = t.rng.choice((0, 1, 2, 3)) if any_kind and i else t.rng.choice((0, 1))
        data = t.floats(4, -40, 40) if k == 1 else t.rng.randint(-20000, 20000) & 0xFFFFFFFF
        b += struct.pack('<II', k | (0x80 if i == n - 1 else 0), data)
    return t.bytes(bytes(b))


def _hitobj(t, any_kind=False, lively=False):
    """a hit object (0x40 bytes): random kind bits, team, hit points, record and parts. lively: most of them can
    be hit (a team that meets the others', no 0x10 kind, hit points, a record or any)"""
    o = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    kind = t.rng.getrandbits(8) | (t.rng.getrandbits(1) << 8 if t.rng.random() < 0.2 else 0)
    if t.rng.random() < 0.3 and not lively:
        kind &= ~0x80
    if lively:
        kind &= ~0x80
        kind = kind | 0x10 if t.rng.random() < 0.4 else kind & ~0x10
    struct.pack_into('<H', o, 0, kind)
    o[2] = t.rng.getrandbits(8)
    if lively and t.rng.random() < 0.7:
        o[2] = 0x33
    o[0xC] = t.rng.choice((0xFF, t.u32(0, 199)))
    o[0xD] = t.rng.choice((0xFF, 0xFF, t.u32(0, 199)))
    struct.pack_into('<H', o, 8, t.rng.choice((0, 1, 2, 5, t.u32(0, 300))) if not lively
                     or t.rng.random() < 0.2 else t.u32(1, 300))
    if lively and t.rng.random() < 0.7:
        o[0xD] = 0xFF
    struct.pack_into('<I', o, 0x24, _parts(t, t.rng.choice((1, 2, 3)), any_kind))      # b1's list (+0x10 + 0x14)
    struct.pack_into('<I', o, 0x3C, _parts(t, t.rng.choice((1, 2, 3)), any_kind))
    return bytes(o)


def _node(t, obj, in1=None, in2=None, any_first=True):
    """a hit node (0x1C bytes) of obj: its bounds' places (a centre, maybe, and the first part's place) and
    its in-view bytes; the first parts' places are a block of 4 places, so the parts can walk them"""
    n = bytearray(0x1C)
    struct.pack_into('<I', n, 0, obj)
    n[4] = t.rng.choice((1, 1, 1, 0)) if in1 is None else in1
    n[5] = t.rng.choice((1, 1, 1, 0)) if in2 is None else in2
    struct.pack_into('<I', n, 8, _sphere(t) if t.rng.random() < 0.5 else 0)
    struct.pack_into('<I', n, 0xC, _pspheres(t))
    struct.pack_into('<I', n, 0x10, _sphere(t) if t.rng.random() < 0.5 else 0)
    struct.pack_into('<I', n, 0x14, _pspheres(t))
    return n


def _lists(t, sizes=None, lively=False):
    """the five sides' lists: each of 0 to 3 nodes, chained, the head and tail poked; returns the nodes"""
    made = []
    for k in range(5):
        head = tail = 0
        for _ in range(sizes[k] if sizes else t.rng.choice((0, 1, 1, 2, 3))):
            n = _node(t, t.bytes(_hitobj(t, lively=lively)),
                      in1=None if not lively else int(t.rng.random() < 0.85),
                      in2=None if not lively else int(t.rng.random() < 0.85))
            a = t.bytes(bytes(n))
            if head == 0:
                head = a
            else:
                t.mem[tail - ARENA + 0x18:tail - ARENA + 0x1C] = struct.pack('<I', a)
            tail = a
            made.append(a)
        t.poke32(HEAD + 8 * k, head)
        t.poke32(TAIL + 8 * k, tail)
    return made


def _camera(t):
    """the camera's work with its distance (+8) at random"""
    cam = bytearray(t.rng.getrandbits(8) for _ in range(0xA8))
    struct.pack_into('<i', cam, 8, t.rng.randint(-600, 600))
    t.poke32(CAM, t.bytes(bytes(cam)))


def _places_pool(t, k=16):
    """the place pool: hit_place_next at a blank pool of k places"""
    p = t.buf(0x10 * k)
    t.poke32(PLACE_NEXT, p)
    return p


def _nodes_pool(t, k=8):
    """the node pool: hit_node_next at k nodes, each with its places made (the bounds' places are the stub's to
    give, so they are here already)"""
    b = bytearray()
    for _ in range(k):
        b += _node(t, 0)
    p = t.bytes(bytes(b))
    t.poke32(NODE_NEXT, p)
    return p


def hit_list_add(t):
    t.shallow = True                        # obj_places runs the matrix routines (not this routine's own code)
    side = t.rng.randint(0, 4)
    _lists(t, sizes=[0 if k == side and t.rng.random() < 0.5 else t.rng.choice((1, 2)) for k in range(5)])
    _nodes_pool(t)
    _places_pool(t)
    _camera(t)
    for i in range(200):
        _rec(t, i, used=1, obj=False)
    o = t.bytes(_hitobj(t))
    return [side, o]


def hit_respond(t):
    """a hit of a on b at a place: the hit points, the flags, the score and the place effect (shallow: the
    sound and the score are not run). The power is small or large, the hit points small or large, so that
    the damage is taken whole or only in part"""
    t.shallow = True
    a = bytearray(_hitobj(t))
    b = bytearray(_hitobj(t))
    struct.pack_into('<H', a, 6, t.rng.choice((0, 1, 2, 3, 10, 40, 300)) if t.rng.random() < 0.4 else t.u32(0, 6))
    struct.pack_into('<H', b, 8, t.rng.choice((0, 1, 2, 5, 60, 400)) if t.rng.random() < 0.5 else 400)
    if b[0xC] != 0xFF and t.rng.random() < 0.4:
        a[0xD] = b[0xC]                     # the object a can hit only b's record
    if t.rng.random() < 0.7:
        struct.pack_into('<H', a, 0, struct.unpack_from('<H', a, 0)[0] | 0x40)
    if t.rng.random() < 0.7:
        struct.pack_into('<H', b, 0, struct.unpack_from('<H', b, 0)[0] & ~2)
    if t.rng.random() < 0.6:
        struct.pack_into('<H', b, 0, struct.unpack_from('<H', b, 0)[0] & ~4)
    team = t.u32(0, 255)
    if t.rng.random() < 0.4:
        b[2] = team & 3 | (b[2] & 0xFC)
    return [team, t.u32(0, 4), t.u32(0, 4), _sphere(t), t.bytes(bytes(a)), t.bytes(bytes(b))]


def hit_pair(t):
    t.ret = 'r0'
    a = t.bytes(bytes(_node(t, 0)))
    b = t.bytes(bytes(_node(t, 0)))
    return [a, b]


def hit_check(t):
    t.shallow = True                        # its response plays sounds (score_add's extends): the callees are noted
    _lists(t, lively=True)
    return [t.rng.choice(((2, 3), (1, 4), (4, 0), (3, 0), (t.u32(0, 4), t.u32(0, 4))))[0],
            t.rng.choice(((2, 3), (1, 4), (4, 0), (3, 0), (t.u32(0, 4), t.u32(0, 4))))[1]]


def hit_frame(t):
    t.shallow = True
    t.poke8(0x8C1E7E94, t.rng.choice((0, 0, 1, 3)))
    t.poke8(FX_KIND, t.rng.choice((0, 1, 2, 3)))
    t.poke32(FX_POS, t.u32(0, 0xFFFF))
    t.poke32(FX_POS + 4, t.u32(0, 0xFFFF))
    t.poke32(FX_POS + 8, t.u32(0, 0xFFFF))
    return []


def hit_start(t):
    """the lists and the effect's place are whatever the game had: the stub collide_init leaves the lists as they
    are, so they are given at random (the place's three words are set to 0 by the routine)"""
    t.shallow = True
    for k in range(11):
        t.poke32(0x8C1E7EA4 + 4 * k, t.rng.getrandbits(32))
    for k in range(3):
        t.poke32(FX_POS + 4 * k, t.rng.getrandbits(32))
    return []


NJ_GET_TRANSLATION, NJ_PUSH, NJ_POP, NJ_TRANSLATE = 0x8C0577A8, 0x8C05A460, 0x8C05A2DC, 0x8C05D18C


def hit_nearest(t):
    """the matrix routines are recorded (they run on the matrix stack of the SDK): njGetTranslation gives the
    point the test chose"""
    t.ret = 'r0'
    c = _Calls(t)
    c.replace(NJ_PUSH, '', 0, 1)
    c.replace(NJ_POP, '', 0, 2)
    c.replace(NJ_TRANSLATE, 'pfff', 0, 3)
    tp = [t.rng.uniform(-60, 60), t.rng.uniform(-60, 60), t.rng.uniform(-60, 60)]
    c.replace(NJ_GET_TRANSLATION, 'p-', 0, 4, put=((1, list(struct.unpack('<3I', struct.pack('<3f', *tp)))),))
    _camera(t)
    big = t.rng.random() < 0.3          # no record's cost under its hit points: the nearest of all is taken
    for i in range(200):
        ob = bytearray(_hitobj(t))
        cost = 0xFFFF if big else t.rng.choice((0, 3, 40, 200))
        if not big and t.rng.random() < 0.3:
            struct.pack_into('<H', ob, 8, cost)          # hit points equal to the cost: not under them
        o = t.bytes(bytes(ob))
        _rec(t, i, used=t.rng.choice((0, 1, 1, 1)), flag=t.rng.choice((0, 1, 1)), obj=False)
        t.poke8(0x8C1FDED8 + 0x20 * i + 2, cost & 0xFF)
        t.poke8(0x8C1FDED8 + 0x20 * i + 3, cost >> 8)
        t.poke32(0x8C1FDED8 + 0x20 * i + 0x1C, o)
    mode = t.u32(0, 2)
    p = t.floats(3, -60, 60)
    return [p, mode]

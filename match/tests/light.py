"""tests for match/src/light.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

LIGHT, LIGHT_COUNT, LIGHT_KIND = 0x8C175424, 0x8C17541C, 0x8C175420

SIGS = {
    # Ninja's chunk-model lights (light.c says which is which)
    'FUN_8c04173c': 'fff', 'FUN_8c04174a': 'ff', 'FUN_8c041758': 'fff',
    'FUN_8c0423f8': 'fff', 'FUN_8c042406': 'ff', 'njCnkSetSimpleLightColor': 'fff',
    'FUN_8c03d954': 'i', 'FUN_8c03d976': 'ii', 'FUN_8c03d9ae': 'fff', 'FUN_8c03d9bc': 'ifff',
    'FUN_8c03d9d4': 'ifff', 'FUN_8c03da0c': 'ifff', 'FUN_8c03da3e': 'iff', 'FUN_8c03da56': '',
    'FUN_8c043d1c': 'i', 'FUN_8c043d3e': 'ii', 'FUN_8c043d76': 'fff', 'FUN_8c043d84': 'ifff',
    'FUN_8c043d9c': 'ifff', 'FUN_8c043dd4': 'ifff', 'FUN_8c043e06': 'iff', 'FUN_8c043e1e': '',
    'njUnitMatrix': 'p', 'njRotateX': 'pi', 'njRotateY': 'pi',
    'light_matrices': 'i', 'light_lerp': 'fpp', 'light_fade_start': 'ppi',
}


def _light(t):
    """the light's 0x40 bytes: two angles, then floats"""
    t.poke32(LIGHT, t.rng.randrange(-0x10000, 0x10000))
    t.poke32(LIGHT + 4, t.rng.randrange(-0x10000, 0x10000))
    for o in range(8, 0x40, 4):
        t.pokef(LIGHT + o, t.rng.uniform(-2.0, 2.0))


def _set(t):
    """a LightSet: two angles and 11 floats"""
    return t.bytes(struct.pack('<2i', t.rng.randrange(-0x10000, 0x10000), t.rng.randrange(-0x10000, 0x10000)) +
                   b''.join(struct.pack('<f', t.rng.uniform(0.0, 2.0)) for _ in range(11)))


def light_view(t):
    t.shallow = True
    _light(t)
    return [t.rng.randrange(-0x10000, 0x10000) & 0xFFFFFFFF for _ in range(4)]


def light_matrices(t):
    t.shallow = True
    return [t.rng.getrandbits(32) & ~3 | t.u32(0, 3)]


def light_frame(t):
    t.shallow = True
    _light(t)
    t.poke8(LIGHT_COUNT, t.u32(0, 4))
    return []


def light_init(t):
    _light(t)
    return []


def light_add(t):
    t.shallow = True
    t.poke8(LIGHT_COUNT, t.rng.choice((0, 1, 2, 3, 4, 4)))
    return [t.rng.getrandbits(32), t.floats(3), t.floats(3, 0.0, 1.0), t.f(1.0, 50.0), t.f(50.0, 500.0)]


def light_point(t):
    t.shallow = True
    return [t.rng.getrandbits(32) & ~3 | t.u32(0, 3), t.floats(3), t.floats(3, 0.0, 1.0), t.f(1.0, 50.0),
            t.f(50.0, 500.0)]


def light_point_off(t):
    t.shallow = True
    return [t.rng.getrandbits(32) & ~3 | t.u32(0, 3)]


def light_lerp(t):
    _light(t)
    return [t.f(0.0, 1.0), _set(t), _set(t)]


def light_fade_update(t):
    """the task's work (two LightSets, t, step) with its task header before it; t passes 1 on some calls"""
    _light(t)
    hdr = t.bytes(bytes(0x18))
    _set(t)
    _set(t)
    t.bytes(struct.pack('<ff', t.rng.uniform(0.0, 1.2), t.rng.choice((0.25, 1 / 30.0, 1 / 300.0, 1.0))))
    return [hdr + 0x18]


def light_fade_start(t):
    # frames with the top bit set: the game converts it as a signed int, then adds 2**32 (a compiler's unsigned step)
    return [_set(t), _set(t), t.u32(1, 600) if t.rng.random() < 0.7 else t.u32(0x80000000, 0xFFFFFFFF)]


def light_fade_to(t):
    _light(t)
    return [_set(t), t.u32(1, 600)]

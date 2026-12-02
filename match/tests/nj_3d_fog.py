"""tests for match/src/nj_3d_fog.c (tools/difftest.py; match/GUIDE.md says how they are written).

njGenerateFogTable3 runs deep: its frexp is the game's own (no hardware). Kamui's fog density is a recorder (model.py's
_Calls), which notes the density and gives nothing back. Its inputs cover both the density's two values (near below
-65535 or not), the far value over 256 above the near or not (the table's last step), and counts of 0 and more.
njSetFogColor, njFogEnable and njSetFogTable are shallow: their callees (Kamui's and njFogMode) are noted only."""
from model import _Calls

KM_FOG_DENSITY = 0x8C033960
SIGS = {'kmSetFogTableColor': 'i', 'njFogMode': 'i', 'kmSetFogTable': 'p'}


def njGenerateFogTable3(t):
    c = _Calls(t)
    c.replace(KM_FOG_DENSITY, 'i', 0, 1)
    tie = None
    if t.rng.random() < 0.15:
        n = t.f(-80000.0, -65536.0)
    elif t.rng.random() < 0.35:
        # a table value exactly at -n with the far value over 256 at or below n: the first entry (1/1, or 1/2 for
        # the other: the far value is -n, so the count's tie is at the first entry when far / n is 1)
        tie = t.rng.choice((-1.0, -0.5))
        n = t.f(tie, tie)
    else:
        n = t.f(-1000.0, 300.0)
    far = t.rng.choice((t.rng.uniform(-60000.0, -1000.0), t.rng.uniform(-1000.0, -1.0), 0.0,
                        t.rng.uniform(-300.0, -0.5)))
    if tie is not None:
        far = tie
    return [t.buf(520), n, t.f(far, far)]     # 8 bytes past the table: a store beyond it shows


def njSetFogColor(t):
    t.shallow = True
    return [t.rng.getrandbits(32)]


def njFogEnable(t):
    t.shallow = True
    return []


def njSetFogTable(t):
    t.shallow = True
    return [t.buf(512)]

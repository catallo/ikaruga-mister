"""tests for match/src/nj_cnk_simple_td8e_db.c (tools/difftest.py; match/GUIDE.md says how they are written). Entries,
strips and nj_flags as in nj_cnk_simple_td8e.py (its helpers): bit 17 (the uv scroll) set on about half the calls."""
from nj_cnk_simple_td8e import _k, _align, vbuf, strips, setup


def njCnkSimpleTextureD8EnvDb(t):
    setup(t, k=_k('db'))
    d, fl = strips(t)
    return [d, vbuf(t), fl, _align(t, 32 * 60)]

"""tests for match/src/nj_cnk_simple_td8e_clip.c (tools/difftest.py; match/GUIDE.md says how they are written). Entries,
strips and nj_flags as in nj_cnk_simple_td8e.py (its helpers), with the entries' zn mostly over 1.0 and sometimes 1.0, below
1.0 or negative, so that triangles are in front, cut or dropped; the NearClip routines are the game's own (in both runs)."""
from nj_cnk_simple_td8e import _k, _align, vbuf, strips, setup


def njCnkSimpleTextureD8EnvClip(t):
    setup(t, k=_k('c', 60))
    d, fl = strips(t)
    return [d, vbuf(t, True), fl, _align(t, 32 * 200)]


def njCnkSimpleTextureD8EnvDbClip(t):
    setup(t, k=_k('dc', 60))
    d, fl = strips(t)
    return [d, vbuf(t, True), fl, _align(t, 32 * 200)]


njCnkSimpleTextureD8EnvClip.calls = 60
njCnkSimpleTextureD8EnvDbClip.calls = 60

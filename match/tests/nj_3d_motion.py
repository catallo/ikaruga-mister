"""tests for match/src/nj_3d_motion.c (tools/difftest.py; match/GUIDE.md says how they are written). Each routine is a jump to
njDrawMotionLink with its model drawing routine in r6: shallow, so njDrawMotionLink is only noted (its arguments: the object,
the link, the rate in fr4 and the drawing routine, compared by its address)."""
SIGS = {'njDrawMotionLink': 'ppfp'}


def njCnkEasyDrawMotionLink(t):
    t.shallow = True
    return [t.buf(0x40), t.buf(0x40), t.f(0.0, 60.0)]


def njCnkEasyMultiDrawMotionLink(t):
    t.shallow = True
    return [t.buf(0x40), t.buf(0x40), t.f(0.0, 60.0)]


def njCnkSimpleDrawMotionLink(t):
    t.shallow = True
    return [t.buf(0x40), t.buf(0x40), t.f(0.0, 60.0)]


def njCnkSimpleMultiDrawMotionLink(t):
    t.shallow = True
    return [t.buf(0x40), t.buf(0x40), t.f(0.0, 60.0)]

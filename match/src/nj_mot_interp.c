/* nj_mot_interp.c: the motion interpolation (the SDK's njMotionInterpol) the game's motions use: the factor getters of
   the motion being walked (position and scale: three floats; short angles) and the interpolations of three floats
   (linear, and the Overhauser spline) and three short angles (linear). Only these kinds are in the game's motion files. */
#include "sdk.h"
#include "nj_cnk.h"
#include "nj_mot_core.h"
#include "nj_mot_interp.h"

void njMotionIntLinearQ(const void *keys, Uint32 count, Float frame, Float *out);   /* 8C0592B8 (the SDK's) */
void njMotionIntEvent(const void *keys, Uint32 count, Float frame, Uint16 *out);    /* 8C05957E (the SDK's) */
/* 8C059034: the motion's next factor as three floats into out: 1, or 0 when the node has no keys for it (_njGetMotionFloat3) */
Sint32 njGetMotionFloat3(Float *out)
{
    NjMotionInfo *m = nj_motion_cur;

    if (m->p[m->factor] == 0) {
        m->factor++;
        return 0;
    }
    m->int_f3(m->p[m->factor], m->nb[m->factor], m->frame, out);
    nj_motion_cur->factor++;
    return 1;
}

/* 8C0591BA: the same for three short angles (_njGetMotionSangle3) */
Sint32 njGetMotionSangle3(Sangle *out)
{
    NjMotionInfo *m = nj_motion_cur;

    if (m->p[m->factor] == 0) {
        m->factor++;
        return 0;
    }
    m->int_sa3(m->p[m->factor], m->nb[m->factor], m->frame, out);
    nj_motion_cur->factor++;
    return 1;
}

/* 8C0592F2: three floats between the two keys the frame lies between */
void njMotionIntLinearF3(const NJS_MKEY_F *keys, Uint32 count, Float frame, Float *out)
{
    const NJS_MKEY_F *a, *b;
    Float t;

    njGetMotionLinearKeys(frame, keys, 16, count, (const Uint32 **)&a, (const Uint32 **)&b, &t);
    out[0] = CNK_FMAC(t, b->key[0] - a->key[0], a->key[0]);
    out[1] = CNK_FMAC(t, b->key[1] - a->key[1], a->key[1]);
    out[2] = CNK_FMAC(t, b->key[2] - a->key[2], a->key[2]);
}

/* 8C05949A: three short angles between the two keys the frame lies between */
void njMotionIntLinearSA3(const NJS_MKEY_SA *keys, Uint32 count, Float frame, Sangle *out)
{
    const NJS_MKEY_SA *a, *b;
    Float t;

    njGetMotionLinearKeys16(frame, keys, 8, count, (const Uint16 **)&a, (const Uint16 **)&b, &t);
    out[0] = (Sangle)(Sint32)CNK_FMAC(t, (Float)(Sint16)(b->key[0] - a->key[0]), (Float)a->key[0]);
    out[1] = (Sangle)(Sint32)CNK_FMAC(t, (Float)(Sint16)(b->key[1] - a->key[1]), (Float)a->key[1]);
    out[2] = (Sangle)(Sint32)CNK_FMAC(t, (Float)(Sint16)(b->key[2] - a->key[2]), (Float)a->key[2]);
}

/* 8C0595D0: three floats on the Overhauser (Catmull-Rom) spline through the keys: the one the frame is after, the one before
   (the last when it is the first), the one after and the next (the keys go round); the fraction is the frame's way
   from the first to the second */
void njMotionIntOverhauserF3(const NJS_MKEY_F *keys, Uint32 count, Float frame, Float *out)
{
    Float gap[2] = {1.0f, 1.0f};
    Float f, t, t2, t3, w0, w1, w2, w3, key;
    const NJS_MKEY_F *p0, *p1, *p2, *p3;
    Uint32 i;
    Sint32 diff;

    f = frame;
    if (!(2147483648.0f > f))
        f = f - (2147483648.0f + 2147483648.0f);
    i = njMotionSearchKey(keys, 16, count, (Uint32)(Sint32)f);
    p0 = (const NJS_MKEY_F *)((const Uint8 *)keys + ((count + i - 1) % count) * 16);
    p1 = (const NJS_MKEY_F *)((const Uint8 *)keys + i * 16);
    p2 = (const NJS_MKEY_F *)((const Uint8 *)keys + ((i + 1) % count) * 16);
    p3 = (const NJS_MKEY_F *)((const Uint8 *)keys + ((i + 2) % count) * 16);
    diff = (Sint32)p2->keyframe - (Sint32)p1->keyframe;
    gap[1] = (Float)diff;
    if (gap[1] < 0.0f)
        gap[1] = gap[1] + 4294967296.0f;
    key = (Float)(Sint32)p1->keyframe;
    if ((Sint32)p1->keyframe < 0)
        key = key + 4294967296.0f;
    t = (frame - key) / gap[diff > 0];
    t2 = t * t;
    t3 = t * t2;
    w0 = ((t2 * 2.0f - t) - t3) * 0.5f;
    w1 = (t3 * 1.5f - t2 * 2.5f) + 1.0f;
    w2 = (t * 0.5f - t3 * 1.5f) + t2 * 2.0f;
    w3 = (t3 - t2) * 0.5f;
    out[0] = CNK_FMAC(w3, p3->key[0], CNK_FMAC(w2, p2->key[0], CNK_FMAC(w0, p0->key[0], w1 * p1->key[0])));
    out[1] = CNK_FMAC(w3, p3->key[1], CNK_FMAC(w2, p2->key[1], CNK_FMAC(w0, p0->key[1], w1 * p1->key[1])));
    out[2] = CNK_FMAC(w3, p3->key[2], CNK_FMAC(w2, p2->key[2], CNK_FMAC(w0, p0->key[2], w1 * p1->key[2])));
}

/* 8C05916C: the motion's next factor as three angles into out: 1, or 0 when the node has no keys for it (_njGetMotionAngle3) */
Sint32 njGetMotionAngle3(void *out)
{
    NjMotionInfo *m = nj_motion_cur;

    if (m->p[m->factor] == 0) {
        m->factor++;
        return 0;
    }
    m->int_a3(m->p[m->factor], m->nb[m->factor], m->frame, out);
    nj_motion_cur->factor++;
    return 1;
}

/* 8C059208: the same for a quaternion, which the SDK's njMotionIntLinearQ interpolates (_njGetMotionQuaternion) */
Sint32 njGetMotionQuaternion(void *out)
{
    NjMotionInfo *m = nj_motion_cur;

    if (m->p[m->factor] == 0) {
        m->factor++;
        return 0;
    }
    njMotionIntLinearQ(m->p[m->factor], m->nb[m->factor], m->frame, (Float *)out);
    nj_motion_cur->factor++;
    return 1;
}

/* 8C059256: the same for the event bits, which the SDK's njMotionIntEvent takes (_njGetMotionEvent): 1, or 0 with no keys */
Sint32 njGetMotionEvent(Uint16 *out)
{
    NjMotionInfo *m = nj_motion_cur;

    if (m->p[m->factor] == 0) {
        m->factor++;
        return 0;
    }
    njMotionIntEvent(m->p[m->factor], m->nb[m->factor], m->frame, out);
    nj_motion_cur->factor++;
    return 1;
}

/* 8C0593C6: one angle between the two keys the frame lies between: the first key's angle (its 32-bit word) plus the fraction
   times the difference of the two angles' low 16 bits (8-byte keys: the frame, then the angle) */
void njMotionIntLinearA1(const void *keys, Uint32 count, Float frame, Sint32 *out)
{
    const Uint32 *a, *b;
    Float t;

    njGetMotionLinearKeys(frame, keys, 8, count, &a, &b, &t);
    out[0] = (Sint32)(t * (Float)(Sint16)(b[1] - a[1]) + (Float)(Sint32)a[1]);
}

/* 8C059410: three angles between the two keys the frame lies between, as njMotionIntLinearA1 (16-byte keys: the frame, then
   the three angles) */
void njMotionIntLinearA3(const void *keys, Uint32 count, Float frame, Sint32 *out)
{
    const Uint32 *a, *b;
    Float t;

    njGetMotionLinearKeys(frame, keys, 16, count, &a, &b, &t);
    out[0] = (Sint32)(t * (Float)(Sint16)(b[1] - a[1]) + (Float)(Sint32)a[1]);
    out[1] = (Sint32)(t * (Float)(Sint16)(b[2] - a[2]) + (Float)(Sint32)a[2]);
    out[2] = (Sint32)(t * (Float)(Sint16)(b[3] - a[3]) + (Float)(Sint32)a[3]);
}

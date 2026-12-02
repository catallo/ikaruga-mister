/* nj_mot_core.c: Ninja's motion core (the SDK's njMotionCore): a motion's nodes walked one after another (the slot
   being walked, njStartMotionEx, njSetNextMotionNodeEx) and the search for the two keys a frame lies between. */
#include "sdk.h"
#include "nj_mot_core.h"

extern NjMotionIntFn nj_motion_tab_f3[2];       /* 8C0DA6B0: linear, spline */
extern NjMotionIntFn nj_motion_tab_a3[2];       /* 8C0DA6B8 */
extern NjMotionIntFn nj_motion_tab_a1[2];       /* 8C0DA6C0 */
extern NjMotionIntFn nj_motion_tab_sa3[2];      /* 8C0DA6C8 */
extern Uint32 nj_unk_a6a8;                      /* 8C0DA6A8: the motion callback (nj_system.c) */

/* 8C058D78: the next node of the motion: its key arrays and counts, and the first factor */
void njSetNextMotionNodeEx(void)
{
    Uint8 *node;

    node = nj_motion_cur->node + nj_motion_cur->stride;
    nj_motion_cur->node = node;
    nj_motion_cur->p = (void **)node;
    nj_motion_cur->nb = (Uint32 *)(node + nj_motion_cur->nb_off);
    nj_motion_cur->factor = 0;
}

/* 8C058D9C: starts walking the motion (a null one is the default at mwg_rnv_dfno) from the frame, in the slot in use.
   A node holds the key arrays and counts of as many factors as the motion's function word says (the bits 6 and 7
   say it is a spline); the position and scale take the float interpolation, the angles theirs. */
void njStartMotionEx(const NJS_MOTION *motion, Float frame)
{
    Uint32 spline;
    Uint32 nodes;

    if (motion == 0)
        motion = &mwg_rnv_dfno;
    nj_motion_cur->node = (Uint8 *)motion->mdata;
    spline = (motion->inp_fn & 0xC0) != 0;
    nj_motion_cur->nbFrame = motion->nbFrame;
    nj_motion_cur->type = motion->type;
    nj_motion_cur->frame = frame;
    nj_motion_cur->factor = 0;
    nodes = motion->inp_fn & 0xFF3F;
    nj_motion_cur->nb_off = nodes * 4;
    nj_motion_cur->stride = nj_motion_cur->nb_off + nj_motion_cur->nb_off;
    nj_motion_cur->p = (void **)nj_motion_cur->node;
    nj_motion_cur->nb = (Uint32 *)(nj_motion_cur->node + nj_motion_cur->nb_off);
    nj_motion_cur->factor = 0;
    nj_motion_cur->int_f3 = nj_motion_tab_f3[spline];
    nj_motion_cur->int_a3 = nj_motion_tab_a3[spline];
    nj_motion_cur->int_sa3 = nj_motion_tab_sa3[spline];
    nj_motion_cur->int_a1 = nj_motion_tab_a1[0];
}

/* 8C058E22: the slot in use is the one at info */
void njSetCurMotionInfoPtr(NjMotionInfo *info)
{
    nj_motion_cur = info;
}

/* 8C058E28: the slot in use is slot 0 or 1 */
void njSetCurMotionInfoSlot(int slot)
{
    nj_motion_cur = &nj_motion_info[slot];
}

/* 8C058E3E: the last of count keys (stride bytes apart, the first word of each its frame, rising) whose frame is not after
   key (Sega's _njMotionSearchKey: a binary search) */
Uint32 njMotionSearchKey(const void *keys, Uint32 stride, Uint32 count, Uint32 key)
{
    Uint32 lo, mid;

    lo = 0;
    while (count - lo > 1) {
        mid = (lo + count) >> 1;
        if (key < *(const Uint32 *)((const Uint8 *)keys + stride * mid))
            count = mid;
        else
            lo = mid;
    }
    return lo;
}

/* 8C058E70: the two keys a frame lies between and how far it is from the first to the second (0 to 1) (_njGetMotionLinearKeys).
   After the last key the second is the first of all, and the fraction is the frame less that key's. */
void njGetMotionLinearKeys(Float frame, const void *keys, Uint32 stride, Uint32 count, const Uint32 **k0, const Uint32 **k1, Float *t)
{
    Float f, key0;
    Uint32 lo, hi, mid, at;
    const Uint32 *a, *b;
    Sint32 first, gap;

    f = frame;
    if (f > 2147483648.0f)
        f = f + -4294967296.0f;
    at = (Uint32)(Sint32)f;
    lo = 0;
    hi = count;
    while (hi - lo > 1) {
        mid = (lo + hi) >> 1;
        if (at < *(const Uint32 *)((const Uint8 *)keys + stride * mid))
            hi = mid;
        else
            lo = mid;
    }
    a = (const Uint32 *)((const Uint8 *)keys + stride * lo);
    if (lo < count - 1)
        b = (const Uint32 *)((const Uint8 *)keys + (lo + 1) * stride);
    else
        b = (const Uint32 *)keys;
    *k0 = a;
    *k1 = b;
    first = (Sint32)*a;
    gap = (Sint32)*b - first;
    key0 = (Float)first;
    if (first < 0)
        key0 = key0 + 4294967296.0f;
    f = frame - key0;
    if (gap > 0)
        f = f / (Float)gap;
    *t = f;
}

/* 8C058F4E: njMotionSearchKey with 16-bit frames */
Uint32 njMotionSearchKey16(const void *keys, Uint32 stride, Uint32 count, Uint16 key)
{
    Uint32 lo, mid;

    lo = 0;
    while (count - lo > 1) {
        mid = (lo + count) >> 1;
        if (key < *(const Uint16 *)((const Uint8 *)keys + stride * mid))
            count = mid;
        else
            lo = mid;
    }
    return lo;
}

/* 8C058F84: njGetMotionLinearKeys with 16-bit frames (_njGetMotionLinearKeys16) */
void njGetMotionLinearKeys16(Float frame, const void *keys, Uint32 stride, Uint32 count, const Uint16 **k0, const Uint16 **k1, Float *t)
{
    Uint32 at, lo, hi, mid;
    const Uint16 *a, *b;
    Sint16 gap;
    Float f;

    at = (Uint32)(Sint32)frame;
    lo = 0;
    hi = count;
    while (hi - lo > 1) {
        mid = (lo + hi) >> 1;
        if ((Uint16)at < *(const Uint16 *)((const Uint8 *)keys + stride * mid))
            hi = mid;
        else
            lo = mid;
    }
    a = (const Uint16 *)((const Uint8 *)keys + stride * lo);
    if (lo < count - 1)
        b = (const Uint16 *)((const Uint8 *)keys + (lo + 1) * stride);
    else
        b = (const Uint16 *)keys;
    *k0 = a;
    *k1 = b;
    gap = (Sint16)(*b - *a);
    f = frame - (Float)*a;
    if (gap > 0)
        f = f / (Float)gap;
    *t = f;
}

/* 8C059024: sets the function njDrawMotion calls with each object after it is placed */
void njSetMotionCallback(void (*func)(NJS_CNK_OBJECT *obj))
{
    nj_unk_a6a8 = (Uint32)func;
}

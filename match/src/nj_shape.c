/* nj_shape.c: Ninja's compact shapes (the SDK's njShapeCore, njShapeDrawCnk and njShapeInterpol): a chunk model drawn
   with its vertices moved between key shapes. A shape motion has, for each node of the object tree, one record for each
   vertex chunk of the node's model: keys (a frame and a shape's number each) and the chunk's place in a shape's list of
   key vertex chunks. As the tree is walked (njCnkPushPopShape, which is njPushPopMotionLink with this added) each
   vertex chunk of a model is written over, before the model is drawn, with what lies between the two key shapes around
   the frame: positions, normals and colours, whichever the key chunks have. The shapes of the list are in key groups;
   a group's two shapes and the rate between them are found once for each shape motion started and kept in the shape
   buffer (njInitShape's), 16 bytes a group.

   The game's arithmetic: a value is rate * b + (1 - rate) * a, the second product added by fmac (not rounded by
   itself). Our SH-4 build has no fmac, so FMAC there is a product rounded then a sum. The host (the port) makes the
   fused product as the harness's model does: the product and the sum in double, rounded to single once. */
#include "sdk.h"
#include "nj_mot_core.h"
#include "nj_mot_obj.h"
#include "nj_mot_link.h"
#include "nj_shape.h"

#ifdef __MWERKS__
#define FMAC(A, B, C) ((A) * (B) + (C))
#else
#define FMAC(A, B, C) ((Float)((double)(A) * (double)(B) + (double)(C)))
#endif

extern Uint32 nj_unk_a6a8;                      /* 8C0DA6A8: the motion callback (nj_system.c) */
extern const NJS_MOTION *nj_cnk_motion;         /* 8C11F120: the motion njCnkDrawShapeMotion was last given */

NjShapeInfo nj_shape_info[2];                   /* 8C11F0DC */
NjShapeInfo *nj_shape_cur;                      /* 8C11F114 */

/* 8C05AE4C: the shape motion's next node: its vertex chunks' count and keys */
void njSetNextShapeNodeEx(void)
{
    nj_shape_cur->node++;
    nj_shape_cur->nb = nj_shape_cur->node->nb;
    nj_shape_cur->keys = nj_shape_cur->node->p;
}

/* 8C05AE6C: a shape motion started at a frame: its first node, and the stamp counted on */
void njStartShapeEx(const NJS_MOTION *shape, Float frame)
{
    nj_shape_cur->node = (NjShapeNode *)shape->mdata;
    nj_shape_cur->nbFrame = shape->nbFrame;
    nj_shape_cur->frame = frame;
    nj_shape_cur->stamp++;
    nj_shape_cur->nb = nj_shape_cur->node->nb;
    nj_shape_cur->keys = nj_shape_cur->node->p;
}

/* 8C05AE9E: the shape slot in use is info */
void njSetCurShapeInfoPtr(NjShapeInfo *info)
{
    nj_shape_cur = info;
}

/* 8C05AEA4: the shape slot in use is one of the two */
void njSetCurShapeInfoSlot(int slot)
{
    nj_shape_cur = &nj_shape_info[slot];
}

/* 8C05AED8: each vertex chunk of the model that the node has keys for (its first ones, in order) is written over with
   the shape at the frame. A vertex chunk is two 16-bit words (its type in the first's low byte, its size in 32-bit words
   after them), a word of offset and count, then the vertices */
void njCalcShapeVlist(const NJS_CNK_MODEL *cnkmodel)
{
    Uint16 *v = (Uint16 *)cnkmodel->vlist;
    Sint32 i;

    for (i = 0; i < (Sint32)nj_shape_cur->nb; i++) {
        Uint8 type;
        Uint32 size;

        njGetShapeGroupID();
        type = (Uint8)*v++;
        size = *v++;
        v += 2;
        njSetShapeVlist((Uint32 *)v, type);
        v += size * 2 - 2;
        nj_shape_cur->keys++;
    }
}

/* 8C05AF28: the key group of the current vertex chunk (its first key's shape's) becomes the current one; if its place
   has not been found for this shape motion yet, the two keys around the frame are found and their shapes and the rate
   between them kept in the shape buffer */
void njGetShapeGroupID(void)
{
    const Uint32 *k0, *k1;
    Float rate;
    NjShapeKeys *keys;
    Uint32 group;

    group = nj_shape_list->shapes[nj_shape_cur->keys->keys[1]].groupId;
    nj_shape_cur->group = group;
    if (((NjShapeGroup *)nj_shape_buf)[group].stamp != nj_shape_cur->stamp) {
        keys = nj_shape_cur->keys;
        njGetMotionLinearKeys(nj_shape_cur->frame, keys->keys, 8, keys->nb, &k0, &k1, &rate);
        ((NjShapeGroup *)nj_shape_buf)[group].stamp = nj_shape_cur->stamp;
        ((NjShapeGroup *)nj_shape_buf)[group].a = k0[1];
        ((NjShapeGroup *)nj_shape_buf)[group].b = k1[1];
        ((NjShapeGroup *)nj_shape_buf)[group].rate = rate;
    }
}

/* 8C05B034: njPushPopMotionLink with a shape: for the object and each sibling: the matrix pushed, the object's place put
   on it by the motion (with events: the object kept, its hide flag set from the event) or, without a motion, by the
   object itself; the callback called; unless the object is out of the shape motion (flag 0x80) its model's vertex chunks
   are written over with the shape (when the node has keys) and the shape motion goes to its next node; the model drawn
   unless hidden (flag 8); the object put back, the children walked, the matrix popped. Sega's _njCnkPushPopShape */
void njCnkPushPopShape(NJS_CNK_OBJECT *obj)
{
    NJS_CNK_OBJECT save;
    void (*callback)(NJS_CNK_OBJECT *);
    NJS_CNK_MODEL *model;

    do {
        njPushMatrixEx();
        if (nj_cnk_motion != 0) {
            njMotionTransformEx(obj);
            if (nj_motion_event_on != 0) {
                save = *obj;
                njChangeMotionObject(obj);
            }
        } else {
            if ((obj->evalflags & 1) == 0)
                njTranslateEx((NJS_VECTOR *)obj->pos);
            if ((obj->evalflags & 2) == 0) {
                if (obj->evalflags & 0x400)
                    njQuaternionEx2(obj->re_quat, (Float *)obj->ang);
                else
                    njRotateEx(obj->ang, obj->evalflags & 0x20);
            }
            if ((obj->evalflags & 4) == 0)
                njScaleEx((NJS_VECTOR *)obj->scl);
        }
        callback = (void (*)(NJS_CNK_OBJECT *))nj_unk_a6a8;
        if (callback != 0)
            callback(obj);
        if ((obj->evalflags & 0x80) == 0) {
            model = obj->model;
            if (model != 0 && (obj->evalflags & 8) == 0) {
                if (nj_shape_cur->node->p != 0)
                    njCalcShapeVlist(model);
                nj_motion_state->draw(model);
            }
            njSetNextShapeNodeEx();
        } else if (obj->model != 0 && (obj->evalflags & 8) == 0) {
            nj_motion_state->draw(obj->model);
        }
        if (nj_cnk_motion != 0 && nj_motion_event_on != 0)
            *obj = save;
        if (obj->child != 0)
            njCnkPushPopShape(obj->child);
        njPopMatrixEx();
        obj = obj->sibling;
    } while (obj != 0);
}

/* 8C05B1B8: a vertex chunk's vertices (vlist, of the chunk type vtype) written over from the current key group's two
   shapes: what a vertex has (a position; a normal, a colour or a word of flags after it) by the model's chunk type, and
   what of it is written by the key chunks' type: a whole vertex chunk's (position; with a colour; with a normal; with
   both) or the shape kinds' (0x80 normals, 0x81 normals and colours, 0x82 colours). A key chunk is its two 16-bit words
   and then the values: how many vertices is its size by the words a vertex takes. Other types: nothing is done */
void njSetShapeVlist(Uint32 *vlist, Uint32 vtype)
{
    NjShapeGroup *group = (NjShapeGroup *)nj_shape_buf + nj_shape_cur->group;
    const NJS_CSHAPE_KEYGROUP *shapes = nj_shape_list->shapes;
    Uint32 index = nj_shape_cur->keys->index;
    const Uint16 *a = (const Uint16 *)shapes[group->a].cvlist[index].cv;
    const Uint16 *b = (const Uint16 *)shapes[group->b].cvlist[index].cv;
    Sint32 what, words;

    switch ((Uint8)vtype) {
    case 34: what = 1; break;
    case 35: what = 5; break;
    case 36: what = 9; break;
    case 41: what = 3; break;
    case 42: what = 7; break;
    case 43:
    case 44: what = 11; break;
    default: return;
    }
    switch ((Uint8)*a++) {
    case 34: what |= 0x10; words = 3; break;
    case 35: what |= 0x50; words = 4; break;
    case 41: what |= 0x30; words = 6; break;
    case 42: what |= 0x70; words = 7; break;
    case 0x82: what |= 0x40; words = 1; break;
    case 0x80: what |= 0x20; words = 3; break;
    case 0x81: what |= 0x60; words = 4; break;
    default: return;
    }
    words = (Sint32)*a++ / words;
    njSetShapeVlistSub((Float *)vlist, (const Float *)a, (const Float *)(b + 2), what << 16 | words, group->rate);
}

/* 8C05B2EA: n's low 16 bits vertices written at dst from a and b, rate of the way from a to b; n's high bits say what
   a vertex has (1 a position, 2 a normal, 4 a colour, 8 one more word) and what of it the keys have and is written
   (0x10 the position, 0x20 the normal, 0x40 the colour: its four bytes each by itself, cut to a whole number). Sega's
   _njSetShapeVlistSub */
void njSetShapeVlistSub(Float *dst, const Float *a, const Float *b, Uint32 n, Float rate)
{
    Float inv = 1.0f - rate;
    Sint32 what = (Sint16)(n >> 16);
    Uint32 count = n & 0xFFFF;

    do {
        if (what & 1) {
            if (what & 0x10) {
                dst[0] = FMAC(inv, a[0], rate * b[0]);
                dst[1] = FMAC(inv, a[1], rate * b[1]);
                dst[2] = FMAC(inv, a[2], rate * b[2]);
                a += 3;
                b += 3;
            }
            dst += 3;
        }
        if (what & 2) {
            if (what & 0x20) {
                dst[0] = FMAC(inv, a[0], rate * b[0]);
                dst[1] = FMAC(inv, a[1], rate * b[1]);
                dst[2] = FMAC(inv, a[2], rate * b[2]);
                a += 3;
                b += 3;
            }
            dst += 3;
        }
        if (what & 4) {
            if (what & 0x40) {
                const Uint8 *ca = (const Uint8 *)a, *cb = (const Uint8 *)b;
                Uint8 *cd = (Uint8 *)dst;

                cd[0] = (Uint8)(Sint32)FMAC(inv, (Float)ca[0], rate * (Float)cb[0]);
                cd[1] = (Uint8)(Sint32)FMAC(inv, (Float)ca[1], rate * (Float)cb[1]);
                cd[2] = (Uint8)(Sint32)FMAC(inv, (Float)ca[2], rate * (Float)cb[2]);
                cd[3] = (Uint8)(Sint32)FMAC(inv, (Float)ca[3], rate * (Float)cb[3]);
                a++;
                b++;
            }
            dst++;
        }
        if (what & 8)
            dst++;
    } while (--count != 0);
}

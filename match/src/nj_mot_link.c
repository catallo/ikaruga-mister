/* nj_mot_link.c: the draw of a motion on a chunk model's object tree (the SDK's njMotionLinkDraw): njDrawMotionLink (really
   Sega's njDrawMotion: the game's callers pass a motion and a frame, and it starts the motion with njStartMotionObj) and the
   walk of the tree it falls into, _njPushPopMotionLink. */
#include "sdk.h"
#include "nj_mot_core.h"
#include "nj_mot_obj.h"
#include "nj_mot_link.h"

extern Uint32 nj_unk_a6a8;                      /* 8C0DA6A8: the motion callback (nj_system.c) */
extern const NJS_MOTION *nj_cnk_motion;         /* 8C11F120: the motion njCnkDrawShapeMotion was last given */

void njCnkPushPopShape(NJS_CNK_OBJECT *obj);    /* 8C05B034 (the shape tree walk, nj_shape.c) */

NjMotionState *nj_motion_state = (NjMotionState *)0x8C11F0CC;      /* 8C0DA6D0 */

/* 8C059E84: draws the object tree with the motion at the frame, each object's model by draw. The game's code runs on into
   njPushPopMotionLink with the object in r4, and the SDK's header gives its motion as a motion link: it is the motion. */
void njDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion_link, Float rate,
                      Sint32 (*draw)(NJS_CNK_MODEL *cnkmodel))
{
    njStartMotionObj((const NJS_MOTION *)motion_link, rate);
    nj_motion_state->draw = draw;
    njPushPopMotionLink((NJS_CNK_OBJECT *)object);
}

/* 8C059EA2: for the object and each sibling: the matrix pushed, the object's place put on it by the motion (with events: the
   object kept, its hide flag set from the event), the callback called, the model drawn unless hidden (flag 8), the object
   put back, the children walked, the matrix popped. Sega's _njPushPopMotionLink */
void njPushPopMotionLink(NJS_CNK_OBJECT *obj)
{
    NJS_CNK_OBJECT save;
    void (*callback)(NJS_CNK_OBJECT *);

    do {
        njPushMatrixEx();
        njMotionTransformEx(obj);
        if (nj_motion_event_on != 0) {
            save = *obj;
            njChangeMotionObject(obj);
        }
        callback = (void (*)(NJS_CNK_OBJECT *))nj_unk_a6a8;
        if (callback != 0)
            callback(obj);
        if (obj->model != 0 && (obj->evalflags & 8) == 0)
            nj_motion_state->draw(obj->model);
        if (nj_motion_event_on != 0)
            *obj = save;
        if (obj->child != 0)
            njPushPopMotionLink(obj->child);
        njPopMatrixEx();
        obj = obj->sibling;
    } while (obj != 0);
}

/* 8C05AFE0: a chunk model drawn with a motion (at frame) and, when shape is not NULL, a shape motion (at sframe): the motion is
   kept at 8C11F120 and started on the object tree, the draw routine kept in the motion state; the tree is walked as
   njPushPopMotionLink does, or, with a shape, as njCnkPushPopShape does after njStartShapeEx (Sega's njCnkDrawShapeMotion) */
void njCnkDrawShapeMotion(const NJS_CNK_OBJECT *object, const NJS_MOTION *motion, const NJS_MOTION *shape, Float frame, Float sframe,
                          Sint32 (*pDrawFunc)(NJS_CNK_MODEL *cnkmodel))
{
    nj_cnk_motion = motion;
    if (motion != 0)
        njStartMotionObj(motion, frame);
    nj_motion_state->draw = pDrawFunc;
    if (shape == 0) {
        njPushPopMotionLink((NJS_CNK_OBJECT *)object);
        return;
    }
    njSetCurShapeInfoSlot(0);
    njStartShapeEx(shape, sframe);
    njCnkPushPopShape((NJS_CNK_OBJECT *)object);
}

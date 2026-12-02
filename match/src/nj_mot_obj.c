/* nj_mot_obj.c: the motion of a chunk model's objects (the SDK's njMotionObjCore): starting a motion on the object tree
   (which getter each factor of the type takes), what the next object's place is (the motion's, or the object's own when
   it has the skip flag 0x40), and the matrix it makes. */
#include "sdk.h"
#include "nj_mot_core.h"
#include "nj_mot_interp.h"
#include "nj_mot_obj.h"

Sint32 njGetMotionAngle3(void *out);            /* 8C05916C */
Sint32 njGetMotionQuaternion(void *out);        /* 8C059208 */
Sint32 njGetMotionEvent(Uint16 *out);           /* 8C059256: the event bits at this frame; 0 when there are none */
Sint32 njMotionNoFactor(void *out);             /* 8C059E48 */
Sint32 njMotionNoAngle(void *out);              /* 8C059E4C */

/* 8C059ACC: njStartMotionObjEx on the first slot (the game's code runs on into it) */
void njStartMotionObj(const NJS_MOTION *motion, Float frame)
{
    njSetCurMotionInfoSlot(0);
    njStartMotionObjEx(motion, frame);
}

/* 8C059AE6: starts the motion for objects: the getter of each factor by the motion's type (bit 0 position, 1 angles,
   5 short angles, 13 quaternion, 2 scale, 15 events); a factor the type lacks reads as none */
void njStartMotionObjEx(const NJS_MOTION *motion, Float frame)
{
    Uint32 type;

    njStartMotionEx(motion, frame);
    type = nj_motion_cur->type;
    if (type & 1)
        nj_motion_cur->get_pos = (NjMotionGetFn)njGetMotionFloat3;
    else
        nj_motion_cur->get_pos = njMotionNoFactor;
    if (type & 2) {
        nj_motion_cur->get_ang = njGetMotionAngle3;
        nj_motion_cur->get_quat = 0;
        nj_motion_cur->get_sang = 0;
    } else if (type & 0x20) {
        nj_motion_cur->get_ang = 0;
        nj_motion_cur->get_quat = 0;
        nj_motion_cur->get_sang = (NjMotionGetFn)njGetMotionSangle3;
    } else if (type & 0x2000) {
        nj_motion_cur->get_ang = 0;
        nj_motion_cur->get_quat = njGetMotionQuaternion;
        nj_motion_cur->get_sang = 0;
    } else {
        nj_motion_cur->get_ang = njMotionNoAngle;
        nj_motion_cur->get_quat = 0;
        nj_motion_cur->get_sang = 0;
    }
    if (type & 4)
        nj_motion_cur->get_scl = (NjMotionGetFn)njGetMotionFloat3;
    else
        nj_motion_cur->get_scl = njMotionNoFactor;
    if (type & 0x48)
        nj_motion_cur->factor++;
    nj_motion_event_on = (type & 0x8000) != 0;
    nj_motion_event = 0;
}

/* 8C059BCC: the matrix of the object at the motion's frame put on the current matrix: its place, its rotation (angles in
   the order the node data says, or a quaternion), its scale; and the motion on to the next node */
void njMotionTransformEx(const NJS_CNK_OBJECT *obj)
{
    Float pos[3], scl[3];
    Angle ang[3];
    NJS_QUATERNION quat;
    int kind;

    kind = njGetMotionNodeData(obj, pos, ang, scl, &quat);
    njTranslateEx((NJS_VECTOR *)pos);
    if (kind == 0) {
        njRotateEx(ang, 0);
    } else if (kind == 1) {
        njRotateEx(ang, 1);
    } else {
        njQuaternionEx(&quat);
    }
    njScaleEx((NJS_VECTOR *)scl);
}

/* 8C059C2A: the place of the object at the motion's frame: position, rotation, scale: what the motion has (its getters), the
   rest the object's own; all of it the object's own with flag 0x40. Returns 0 for angles in the order Y X Z, 1 for Z X Y
   (flag 0x20), 2 for a quaternion (flag 0x400, or the motion's). The event bits are looked up, hidden when the object is. The motion goes on to its next node. */
int njGetMotionNodeData(const NJS_CNK_OBJECT *obj, Float pos[3], Angle ang[3], Float scl[3], NJS_QUATERNION *quat)
{
    Float *q = (Float *)quat;
    Sint16 sang[3];
    int kind;

    if (obj->evalflags & 0x40) {
        pos[0] = obj->pos[0];
        pos[1] = obj->pos[1];
        pos[2] = obj->pos[2];
        scl[0] = obj->scl[0];
        scl[1] = obj->scl[1];
        scl[2] = obj->scl[2];
        if (obj->evalflags & 0x400) {
            q[0] = obj->re_quat;
            ((Sint32 *)q)[1] = obj->ang[0];
            ((Sint32 *)q)[2] = obj->ang[1];
            ((Sint32 *)q)[3] = obj->ang[2];
            return 2;
        }
        ang[0] = obj->ang[0];
        ang[1] = obj->ang[1];
        ang[2] = obj->ang[2];
        if ((obj->evalflags & 0x20) == 0)
            return 0;
        return 1;
    }
    if (nj_motion_cur->get_pos(pos) == 0) {
        pos[0] = obj->pos[0];
        pos[1] = obj->pos[1];
        pos[2] = obj->pos[2];
    }
    kind = -1;
    if (nj_motion_cur->get_ang == 0) {
        if (nj_motion_cur->get_quat == 0) {
            if (nj_motion_cur->get_sang(sang)) {
                ang[0] = sang[0];
                ang[1] = sang[1];
                ang[2] = sang[2];
                kind = (obj->evalflags & 0x20) ? 1 : 0;
            }
        } else if (nj_motion_cur->get_quat(quat)) {
            kind = 2;
        }
    } else if (nj_motion_cur->get_ang(ang)) {
        kind = (obj->evalflags & 0x20) ? 1 : 0;
    }
    if (kind < 0) {
        if (obj->evalflags & 0x400) {
            q[0] = obj->re_quat;
            ((Sint32 *)q)[1] = obj->ang[0];
            ((Sint32 *)q)[2] = obj->ang[1];
            ((Sint32 *)q)[3] = obj->ang[2];
            kind = 2;
        } else {
            ang[0] = obj->ang[0];
            ang[1] = obj->ang[1];
            ang[2] = obj->ang[2];
            kind = (obj->evalflags & 0x20) ? 1 : 0;
        }
    }
    if (nj_motion_cur->get_scl(scl) == 0) {
        scl[0] = obj->scl[0];
        scl[1] = obj->scl[1];
        scl[2] = obj->scl[2];
    }
    if (nj_motion_event_on != 0 && njGetMotionEvent(&nj_motion_event) == 0) {
        if (obj->evalflags & 8)
            nj_motion_event |= 1;
        else
            nj_motion_event &= 0xFFFE;
    }
    njSetNextMotionNodeEx();
    return kind;
}

/* 8C059E50: with events, the object is hidden (flag 8) when the event bit 0 says so, else shown */
void njChangeMotionObject(NJS_CNK_OBJECT *obj)
{
    if (nj_motion_event_on != 0) {
        if (nj_motion_event & 1)
            obj->evalflags |= 8;
        else
            obj->evalflags &= ~8;
    }
}

/* 8C059E74: whether the motion started has events */
Sint32 njGetMotionEventFlag(void)
{
    return nj_motion_event_on;
}

/* 8C059E48: a getter for a factor the motion lacks: none */
Sint32 njMotionNoFactor(void *out)
{
    return 0;
}

/* 8C059E4C: a getter for the angles of a motion that has none (those of a quaternion motion take the quaternion): none */
Sint32 njMotionNoAngle(void *out)
{
    return 0;
}

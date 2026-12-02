/* nj_mot_obj.h: the motion of a chunk model's object tree (match/src/nj_mot_obj.c) */
#ifndef NJ_MOT_OBJ_H
#define NJ_MOT_OBJ_H

#include "sdk.h"

extern Uint32 nj_motion_event_on;       /* 8C0DA6D4: the motion has events (type bit 15) */
extern Uint16 nj_motion_event;          /* 8C0DA6D8: the current event bits (bit 0: hide) */

void njStartMotionObj(const NJS_MOTION *motion, Float frame);                   /* 8C059ACC */
void njStartMotionObjEx(const NJS_MOTION *motion, Float frame);                 /* 8C059AE6 */
void njMotionTransformEx(const NJS_CNK_OBJECT *obj);                            /* 8C059BCC */
int njGetMotionNodeData(const NJS_CNK_OBJECT *obj, Float pos[3], Angle ang[3], Float scl[3], NJS_QUATERNION *quat);   /* 8C059C2A */
void njChangeMotionObject(NJS_CNK_OBJECT *obj);                                 /* 8C059E50 */
Sint32 njGetMotionEventFlag(void);                                              /* 8C059E74 */

#endif

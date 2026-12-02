/* nj_mot_link.h: the draw of a motion on an object tree (match/src/nj_mot_link.c) */
#ifndef NJ_MOT_LINK_H
#define NJ_MOT_LINK_H

#include "sdk.h"

typedef struct NjMotionState {      /* 8C11F0CC */
    Uint32 unk_00[3];
    Sint32 (*draw)(NJS_CNK_MODEL *model);   /* +0x0c: the model draw routine of the motion being drawn */
} NjMotionState;

extern NjMotionState *nj_motion_state;  /* 8C0DA6D0: points at 8C11F0CC */

void njPushPopMotionLink(NJS_CNK_OBJECT *obj);   /* 8C059EA2 (Sega's _njPushPopMotionLink) */

#endif

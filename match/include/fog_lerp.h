/* fog_lerp.h: the stage's fog changing over time (match/src/fog_lerp.c). The fog's values are kept in the stage's
   state at +0x108 (8C1E7E2C): the colour's three bytes, the range's near and far, and the fade; a task on list 5
   moves them from one set to another over some frames, then ends. fog.h has the fog's own routines. */
#ifndef FOG_LERP_H
#define FOG_LERP_H

#include "sdk.h"
#include "script.h"

/* the fog's values, as stage_state_q keeps them (8C1E7E2C) */
typedef struct FogState {
    Uint8 rgb[3];                   /* +0x00: the colour (fog_color) */
    Uint8 unk_03;
    Float range_near;               /* +0x04: fog_range's near (8C1E7E30) */
    Float range_far;                /* +0x08: fog_range's far (8C1E7E34) */
    Float fade;                     /* +0x0C: fog_fade_set's level (8C1E7E38) */
} FogState;

#define FOG_STATE (*(FogState *)((Uint8 *)&stage_state_q + 0x108))

/* the fog task's work (fog_lerp_create): 0x38 bytes, a task on list 5 with no draw. The values are as FogState
   keeps them, as floats: three colour bytes, near, far, fade; from at +0, to at +0x18, t at +0x30 (0 at the start,
   1 at the end), step at +0x34 (1 over the frames) */
typedef struct FogLerp {
    Float from[6];                  /* +0x00: r, g, b, near, far, fade at the start */
    Float to[6];                    /* +0x18: the same at the end */
    Float t;                        /* +0x30: how far from the start, 0 to 1 */
    Float step;                     /* +0x34: added to t each frame */
} FogLerp;

void fog_lerp(Float t, Float *from, Float *to);         /* 8C086854: the values at t, into the fog's */
void fog_lerp_update(FogLerp *w);                       /* 8C08693C: the task's update: lerp, then the fog */
void fog_lerp_create(Float *from, Float *to, Sint32 frames);    /* 8C086A40: the task (list 5) */
void fog_fade_to(Float *to, Sint32 frames);             /* 8C086AC8: from the fog as it is, to these over frames */

#endif

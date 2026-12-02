/* shard.h: a shard (match/src/shard.c): a piece of model thrown out that flies by its speed, turning, and draws
   its model's motion; it ends when it is above the ground and its motion has ended (a list 4 task). */
#ifndef SHARD_H
#define SHARD_H

#include "sdk.h"

/* a shard's work: 0x28 bytes after the task header (shard_create) */
typedef struct Shard {
    Uint8 hit;                      /* +0x00: 0 at creation; nothing here sets it */
    Uint8 done;                     /* +0x01: 0 at creation; the draw stores model_draw_motion's result (its motion ended) */
    Uint8 side;                     /* +0x02: the create record's byte at +0x38: the model is drawn the other way when set */
    Uint8 unk_03;                   /* +0x03: not set by the routines here */
    Uint8 mflags;                   /* +0x04: motion_step's flags (0 at creation) */
    Uint8 motion;                   /* +0x05: the motion number (0 at creation) */
    Uint16 unk_06;                  /* +0x06 */
    Sint16 unk_08;                  /* +0x08: 0 at creation */
    Uint16 unk_0A;                  /* +0x0A */
    NJS_POINT3 pos;                 /* +0x0C: the create record's place */
    Sint32 angle;                   /* +0x18: its turn about z: -vx * 16384 each frame, 0 at creation */
    Float frame;                    /* +0x1C: the motion's frame (0 at creation), stepped by motion_step */
    Float vy;                       /* +0x20: the record's +0x1C: added to pos.y each frame */
    Float vx;                       /* +0x24: the record's +0x18: added to pos.x each frame */
} Shard;

/* the create's record: the place, the speed, and the side byte */
typedef struct ShardRec {
    NJS_POINT3 pos;                 /* +0x00 */
    Uint8 unk_0C[0x0C];             /* +0x0C */
    Float vx;                       /* +0x18 */
    Float vy;                       /* +0x1C */
    Uint8 unk_20[0x18];             /* +0x20 */
    Uint8 side;                     /* +0x38 */
} ShardRec;

void shard_update(void *work);
void shard_draw(void *work);
Shard *shard_create(ShardRec *rec);

#endif

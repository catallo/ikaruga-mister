/* stage_obj.h: a stage object is a sprite at the screen's middle that waits, fades in, holds and fades out, then ends
   (match/src/stage_obj.c). Its task is on list 0, work 0x1C, made by stage_obj_make. */
#ifndef STAGE_OBJ_H
#define STAGE_OBJ_H

#include "sdk.h"

typedef struct StageObj {
    Uint8 state;                    /* +0x00: 0 waits (wait frames), 1 fades in, 2 holds (hold frames), 3 fades out */
    Uint8 alpha;                    /* +0x01: the sprite's alpha: up 15 a frame in state 1, down 15 in state 3 */
    Uint16 hold;                    /* +0x02: frames to hold, counted down in state 2 */
    Uint16 wait;                    /* +0x04: frames to wait first, counted down in state 0 */
    Uint8 unk_06[2];
    Float x, y, z;                  /* +0x08: where the sprite is (SpritePos: x, y and its z): 320 less the make's x, 240, 1.0019 */
    Uint32 id;                      /* +0x14: the sprite (bank << 16 | set << 8 | sprite) */
    Uint32 flags;                   /* +0x18: the sprite's flags (0x24000000: bits 29 and 26) */
} StageObj;

void stage_obj_make(Float x, Uint32 flags, Uint32 id, Uint16 hold, Uint16 wait);   /* 8C0D0484 */
void stage_obj_update(void *work);                                                 /* 8C0D03FC */
void stage_obj_draw(void *work);                                                   /* 8C0D03A0 */

#endif

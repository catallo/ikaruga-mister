/* boss2_near.h: a piece of the second boss drawn at its depth (match/src/boss2_near.c): its model (motion 0x30002 at
   its frame) in its own matrix, turned by its angles, at its place with the camera's distance taken off its depth.
   It is a part (part.h) with its frame, its matrix (+0x8C) and its step (+0xCC) after it. */
#ifndef BOSS2_NEAR_H
#define BOSS2_NEAR_H

#include "sdk.h"
#include "part.h"

typedef struct Boss2Near {
    Part p;                         /* +0x00: the common part (culled is the model draw's answer) */
    Uint8 unk_68[4];
    Float frame;                    /* +0x6C: the motion's frame */
    Uint8 unk_70[0x1C];
    Float matrix[16];               /* +0x8C: its matrix (njGetMatrix) */
    Sint32 (*step)(void *work);     /* +0xCC */
} Boss2Near;

void boss2_near_draw(void *work);                  /* 8C0AAF84 */

#endif

/* sway_mine.h: a swaying mine (match/src/sway_mine.c): a family B part (part.h) whose extra is a SwayMineExtra (0x14 bytes),
   made by sway_mine_make from a spec and stepped by sway_mine_step. */
#ifndef SWAY_MINE_H
#define SWAY_MINE_H

#include "sdk.h"
#include "part.h"

/* the mine's extra (the room past its work, at +0x78; 0x14 bytes) */
typedef struct SwayMineExtra {
    Sint16 timer;                   /* +0x00: frames to wait in state 0 (the spec's byte +0x39) */
    Uint8 unk_02[2];
    Float base_x;                   /* +0x04: its place x at the make: the centre of its sway */
    Float amp;                      /* +0x08: the spec's float at +0x18: the sway's amplitude */
    Float rate;                     /* +0x0C: added to its speed y each frame in state 1 */
    Sint32 angle;                   /* +0x10: the sway's angle: 0 at the make, 0x200 a frame in state 1, to 0x8000 */
} SwayMineExtra;

Sint32 sway_mine_step(void *work);           /* 8C0BFEEC */
PartB *sway_mine_make(Uint8 *spec);          /* 8C0C0014 */

#endif

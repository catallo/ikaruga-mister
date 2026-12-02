/* dual_place.h: a pair of places that move from a start to a goal by the progress (an angle; aim_lerp blends them),
   for two parts of an object (match/src/dual_place.c). Each part i has a float place and an integer place (the
   blend of two integer places); a part whose hold byte is negative is not moved. The progress is moved by the
   update of the task at 8C0A602C (its work is larger than this struct; this is its first 0xA8 bytes). */
#ifndef DUAL_PLACE_H
#define DUAL_PLACE_H

#include "sdk.h"

typedef struct DualPlace {
    Uint8 unk_00[0x10];
    Sint8 hold[2];                  /* +0x10: per part: negative when the part is not moved */
    Uint8 unk_12[2];
    Float start[2][3];              /* +0x14: each part's start place */
    Float goal[2][3];               /* +0x2C: its goal place */
    Sint32 start_i[2][3];           /* +0x44: its start place as integers (the second blend's start) */
    Sint32 goal_i[2][3];            /* +0x5C: its goal place as integers */
    Sint32 progress;                /* +0x74: the blend's angle: 0 to 0x8000; from 0x8000 on the goals are the places */
    Float place[2][3];              /* +0x78: each part's place */
    Sint32 place_i[2][3];           /* +0x90: each part's place as integers (the blend of start_i and goal_i) */
} DualPlace;

void dual_place_one(Uint8 i, DualPlace *p);     /* 8C0A5564: part i's places by the progress */
Sint32 dual_place_all(DualPlace *p);            /* 8C0A565C: both parts' places; 1 when the progress has reached 0x8000 */

#endif

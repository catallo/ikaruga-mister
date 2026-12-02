/* stage3_set.h: stage 3's set (match/src/stage3_set.c): its banks loaded and freed at the script's points, the floor
   grid and the cue and segment tasks, the scene's start (light, fog) and the fog fade at its opening. */
#ifndef STAGE3_SET_H
#define STAGE3_SET_H

#include "sdk.h"

typedef struct Stage3Cue {          /* a cue task's work, 0x24 bytes */
    Uint8 on;                       /* 1 once its sound has played */
    Uint8 unk_01[3];
    Float rise[4];                  /* +0x04: each one's height, up by its rate */
    Float rate[4];                  /* +0x14: each one's rate, up to 1.0 by 0.05 a frame */
} Stage3Cue;

typedef struct Stage3Seg {          /* a segment task's work, 0xC bytes */
    Uint8 state;                    /* 0 waits for stage 19600; 1 speeds up; then it runs on */
    Uint8 unk_01[3];
    Float pos;                      /* +0x04: its place, wrapped at 800 */
    Float speed;                    /* +0x08: its speed (up to 0.25 in state 1) */
} Stage3Seg;

void stage3_load_bg00(Sint32 async);        /* 8C0AC164 */
void stage3_load_bg01(Sint32 async);        /* 8C0AC17C */
void stage3_load_bg02(Sint32 async);        /* 8C0AC194 */
void stage3_load_obj00(Sint32 async);       /* 8C0AC1AC */
void stage3_load_obj01(Sint32 async);       /* 8C0AC1C4 */
void stage3_load_boss(Sint32 async);        /* 8C0AC1DC */
void stage3_load_first(void);               /* 8C0AC1F4 */
void stage3_free_bg00(void);                /* 8C0AC224 */
void stage3_load_late(void);                /* 8C0AC230 */
void stage3_load_bg02_boss_now(void);      /* 8C0AC26C */
void stage3_free_obj(void);                 /* 8C0AC288 */
void stage3_free_bg01(void);                /* 8C0AC2A0 */
void stage3_grid_draw(void *work);          /* 8C0ABAC8 */
void stage3_grid_update(void *work);        /* 8C0ABD30 */
void stage3_grid_start(void);               /* 8C0ABD58 */
void stage3_grid_start_thunk(void);         /* 8C0ABD70 */
void stage3_cue_draw(void *work);           /* 8C0ABD7C */
void stage3_cue_update(void *work);         /* 8C0ABEBC */
void stage3_cue_start(void);                /* 8C0ABF68 */
void stage3_cue_start_thunk(void);          /* 8C0ABFC0 */
void stage3_seg_draw(void *work);           /* 8C0ABFCC */
void stage3_seg_start(void);                /* 8C0AC118 */
void stage3_seg_start_thunk(void);          /* 8C0AC158 */
void stage3_seg_update(void *work);         /* 8C0AC0A4 (a label, not a routine of the table) */
void stage3_init(void);                     /* 8C0AC2AC */
void stage3_fog_fade(void);                 /* 8C0AC3F0 (falls into 8C0AC3F4, its body) */

#endif

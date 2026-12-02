/* stage4_set.h: stage 4's set (match/src/stage4_set.c): the part (the 0x380-byte work of 8C0B8554, its update) with its
   three boxes' area task, its turn matrix, its draw and its start values. */
#ifndef STAGE4_SET_H
#define STAGE4_SET_H

#include "sdk.h"
#include "area.h"
#include "model.h"

typedef Float Stage4Matrix[16];   /* a 4 by 4 matrix, as njGetMatrix and njSetMatrix take it */

/* a part of stage 4 (the work of its update, 8C0B8554, 0x380 bytes) */
typedef struct Stage4Part {
    NJS_VECTOR pos;                 /* +0x00: its place (njTranslateEx) */
    Uint8 unk_0c[4];
    Angle turn;                     /* +0x10: its turn about Y */
    Uint8 unk_14[0x16];
    Uint8 motion;                   /* +0x2A: the motion of its model */
    Uint8 unk_2b[2];
    Uint8 area_on;                  /* +0x2D: its area task runs while this is set */
    Uint8 area_hit;                 /* +0x2E: its two other areas are probed while this is set */
    Uint8 unk_2f[3];                /* +0x2F to +0x31 */
    Uint8 unk_32[2];
    Float frame;                    /* +0x34: the frame of its model */
    ModelNode *nodes;               /* +0x38: its node tree */
    Uint8 unk_3c;                   /* +0x3C: 2 at its start */
    Uint8 draw_a;                   /* +0x3D: draws its model 0x20008 at mat_2f4 when set */
    Uint8 draw_b;                   /* +0x3E: draws its model 0x20009 at mat_334 when set */
    Uint8 unk_3f;                   /* +0x3F: 4 at its start */
    Uint8 unk_40[0x34];
    Stage4Matrix mat_74;               /* +0x74: its matrix */
    Stage4Matrix mat_b4;               /* +0xB4: its turn's matrix */
    Uint8 unk_f4[0x200];
    Stage4Matrix mat_2f4;              /* +0x2F4 */
    Stage4Matrix mat_334;              /* +0x334 */
    Uint8 unk_374[0x0C];
} Stage4Part;

/* the area task of a part (stage4_area_make): its place and its three boxes (areas) */
typedef struct Stage4Area {
    Stage4Part *part;               /* +0x00: the part whose flags it reads */
    Float pos[3];                   /* +0x04: the place its boxes are probed at */
    Area a0;                        /* +0x10 */
    Area a1;                        /* +0x28 */
    Area a2;                        /* +0x40 */
} Stage4Area;

void stage4_events_a(void);                             /* 8C0B8148 */
void stage4_events_b(void);                             /* 8C0B8158 */
void stage4_events_c(void);                             /* 8C0B8168 */
void stage4_area_update(void *work);                    /* 8C0B8178 */
void stage4_area_make(Stage4Part *p);                   /* 8C0B81D0 */
void stage4_part_turn_matrix(Stage4Part *p);            /* 8C0B826C */
void stage4_part_draw(Stage4Part *p);                   /* 8C0B8380 */
void stage4_part_init(Stage4Part *p);                   /* 8C0B8474 */

#endif

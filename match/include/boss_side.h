/* boss_side.h: a side of a boss (match/src/boss_side.c): its work, with its model tree and its two hit objects (one
   on each side, teams 0x35 and 0x36), and the part that rides on it with its flash (boss_part_draw). Made by
   boss_side_make (task FUN_8c0ac834 for the update, boss_side_draw for the draw, work 0xFC, list 3). */
#ifndef BOSS_SIDE_H
#define BOSS_SIDE_H

#include "sdk.h"
#include "part.h"
#include "collide.h"
#include "model.h"

typedef struct BossSide {
    Uint8 unk_00;                   /* +0x00: 0 when made */
    Uint8 unk_01[3];
    Uint8 unk_04;                   /* +0x04: 4 when made */
    Uint8 unk_05[3];                /* +0x05 .. +0x07: 0 when made */
    Uint8 state;                    /* +0x08: 0 when made; the draw shows the side while this is below 2 */
    Uint8 unk_09;
    Uint8 unk_0A[2];
    Uint8 unk_0C;                   /* +0x0C: 0 when made */
    Uint8 unk_0D[4];
    Uint8 flash;                    /* +0x11: 0 when made; not 0 lets the part on it show its flash (boss_part_draw) */
    Uint8 unk_12[2];
    Sint32 unk_14;                  /* +0x14: 0 when made */
    Sint32 unk_18;                  /* +0x18: 0x2000 when made */
    Sint32 unk_1C;                  /* +0x1C: 0 when made */
    Sint32 unk_20;                  /* +0x20: 0 when made */
    Uint8 unk_24[4];
    Sint32 unk_28;                  /* +0x28: 0 when made */
    Uint8 unk_2C[8];
    Sint32 unk_34;                  /* +0x34: 0 when made */
    Uint8 unk_38[8];
    NJS_POINT3 pos;                 /* +0x40: its place (0, -70, 0) when made; the draw translates to it */
    Uint8 unk_4C[12];
    Uint8 unk_58;                   /* +0x58: 1 when made */
    Uint8 unk_59;                   /* +0x59: 0 when made */
    Uint8 motion;                   /* +0x5A: the motion's number (model_draw_nodes_motion) */
    Uint8 unk_5B;
    Float frame;                    /* +0x5C: the motion's frame, 0 when made */
    Uint8 unk_60[12];
    Sint32 rot_x;                   /* +0x6C: turned about X by this: 0x4000 when made */
    Sint32 aim;                     /* +0x70: aim_angle (2, pos) when made */
    Sint32 unk_74;                  /* +0x74: 0x4000 when made */
    ModelNode *nodes;               /* +0x78: model_nodes_open (0x30000) */
    HitObj hit_a;                   /* +0x7C: its first hit object (team 0x35, hp 400, power 1; kind | 0x82) */
    HitObj hit_b;                   /* +0xBC: its second hit object (team 0x36, the same) */
} BossSide;

/* a part riding on a boss side (its work is 0x80 bytes): a Part (the draw's culled byte, place, speed, angles and hit
   object) and its model, its flash pattern, and the side it is on (its flash byte is read) */
typedef struct BossPart {
    Part p;
    Uint8 unk_68[4];
    Uint16 pattern;                 /* +0x6C: the flash's sprite is 0x1070C + (pattern >> 1 & 3) */
    Uint8 unk_6E[10];
    Uint32 model;                   /* +0x78: its model (bank << 16 | model) */
    BossSide *parent;               /* +0x7C: the boss side it rides on */
} BossPart;

void boss_side_draw(void *work);        /* 8C0AD398: the side's draw */
void boss_side_make(void);              /* 8C0AD5C4: makes the side (DAT_8c200df8 is set to it, or 0) */
void boss_part_draw(void *work);        /* 8C0AD7E4: the riding part's draw, with its flash */

#endif

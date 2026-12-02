/* boss2_arm.h: the second boss's two side pieces (match/src/boss2_arm.c): each hangs from the boss on one side
   (team 0x35 or 0x36) with a hit object and its model. Made by boss2_arm_create; updated by boss2_arm_update (falls
   when the boss's timer starts, bounces, is held up by hits, and falls away once it is drawn) and drawn by
   boss2_arm_draw in the boss's matrix. The task's work is 0x68 bytes, list 3, with its header before it. */
#ifndef BOSS2_ARM_H
#define BOSS2_ARM_H

#include "sdk.h"
#include "collide.h"

/* the second boss as its side pieces see it: the fields they use, at the offsets of the boss's own work
   (boss2_main.h's Boss2: its hit bytes, closing, hurt, timer, heights, five node trees and matrix) */
typedef struct Boss2Host {
    Uint8 hit_ab[2];                /* +0x00: 1 when the part of that side was hit (the piece's side) */
    Uint8 high[2];                  /* +0x02: 1 while a side piece is over 2 high (set by the piece) */
    Uint8 unk_04[0x0A];
    Uint8 closing;                  /* +0x0E: 1 when the ships are held to leave */
    Uint8 hurt;                     /* +0x0F: 0 to 4: how much the boss is hurt */
    Uint8 unk_10[0x114 - 0x10];
    Uint8 timer_on;                 /* +0x114: 1 once the boss's timer has started */
    Uint8 unk_115[0x164 - 0x115];
    Float height[2];                /* +0x164: each side piece's height */
    Uint8 unk_16c[0x354 - 0x16C];
    void *obj[5];                   /* +0x354: the five node trees (model_nodes_close) */
    Float matrix[16];               /* +0x368: the boss's matrix */
} Boss2Host;

typedef struct Boss2Arm {
    Boss2Host *boss;                /* +0x00: the boss: its matrix is the piece's, its flags and heights the piece's */
    Uint8 drawn;                    /* +0x04: the model draw's result (obj_model_draw); 1 ends the piece in state 3 */
    Uint8 bounced;                  /* +0x05: 1 after a state-2 hit has raised it, until the next frame */
    Uint8 state;                    /* +0x06: 0 waits for the boss's timer, 1 falls and bounces, 2 is held, 3 falls away */
    Uint8 side;                     /* +0x07: 0 (across at -6.15) or 1 (at +6.15) */
    Uint32 model;                   /* +0x08: its model: bank 4 << 16 | 2 (side 0) or | 3 */
    Float x;                        /* +0x0C: its place across the boss */
    Float y;                        /* +0x10: its place up (1.5) */
    Float z;                        /* +0x14: its place along (12.96) */
    Float height;                   /* +0x18: how far below its place it is (19.5 when made, 0 on the ground) */
    HitObj hit;                     /* +0x1C: its hit object (obj_init: team 0x35 or 0x36, hp 800, power 1) */
    Sint32 rot_x;                   /* +0x5C: its angles (the draw turns it by these) */
    Sint32 rot_y;                   /* +0x60 */
    Float vel;                      /* +0x64: its speed up or down (-0.01 a frame on the fall) */
} Boss2Arm;

void boss2_free(void *work);                    /* 8C0A4954: the boss's end: its five node trees closed */
void boss2_arm_draw(void *work);                /* 8C0A4F90: the piece's draw, in the boss's matrix */
void boss2_arm_update(void *work);              /* 8C0A503C: the piece's update (its states) */
void boss2_arm_create(Boss2Host *b, Sint32 side);  /* 8C0A5248: makes a piece for side 0 or 1 */

#endif

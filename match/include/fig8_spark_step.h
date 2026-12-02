/* fig8_spark_step.h: the update of a figure-eight controller's spark (match/src/fig8_spark_step.c; fig8_spark.h has its
   make and draw). Its work is 0xA4 bytes on list 4, its task header before it. */
#ifndef FIG8_SPARK_STEP_H
#define FIG8_SPARK_STEP_H

#include "sdk.h"
#include "collide.h"

typedef struct Fig8SparkWork {
    Uint8 unk_00;
    Uint8 state;                    /* +0x01: 0 it flies with its owner, 1 it homes on the ship's place */
    Uint8 ship;                     /* +0x02: the ship nearest its place (whose +0x60.. place it follows) */
    Uint8 kind;                     /* +0x03: its grow bolts' team: 0x11 when 0, else 0x22 */
    Uint8 glow;                     /* +0x04: set when it leaves its owner: its glow is drawn, sprite and scale kept up to date */
    Uint8 side_bit;                 /* +0x05: not 0: its side (it is not ended by the view's edge, nor slowed) */
    Uint16 timer;                   /* +0x06: frames it has gone on */
    Uint8 *owner;                   /* +0x08: the controller's work (its +0x13A: not 0 ends the spark; +0x2C, +0x30: its move) */
    Float speed_lo;                 /* +0x0C: the lower of its speeds */
    Float speed_hi;                 /* +0x10: the higher */
    Float pos[3];                   /* +0x14: its place */
    Sint32 move_a;                  /* +0x20: up by four times the angle's turn a frame */
    Sint32 angle;                   /* +0x24: its heading: turned toward the aim by aim_turn and angle_diff */
    Float speed;                    /* +0x28: its speed: between the two by a sine */
    Float move[3];                  /* +0x2C: its move in the frame (polar_point of its speed and heading) */
    Sint32 turn;                    /* +0x38: how far it may turn a frame (up 0x20 to 0x400, later down 0x10) */
    Sint32 wave;                    /* +0x3C: the angle of the speed's sine (up 0x200, or 0x100 by its side bit, a frame) */
    Float aim[3];                   /* +0x40: the point it homes on: the ship's place, eased to by 5% a frame */
    Float bolt_acc;                 /* +0x4C: its speed added up: a grow bolt for each 4 */
    Sint32 sprite_flags;            /* +0x50 */
    Sint32 sprite;                  /* +0x54: 0x10708 plus a frame (timer >> 1 & 3), as its glow's sprite */
    Float scale_x, scale_y;         /* +0x58, +0x5C: its glow's size, 1.25 to 1.5, new each second frame */
    Float scale;                    /* +0x60: its size, up 0.05 a frame to 1 once it is homing */
    HitObj hit;                     /* +0x64: its hit object (flag +0x67 bit 7: hit: it bursts) */
} Fig8SparkWork;

void fig8_spark_update(void *work);     /* 8C0C9980 */

#endif

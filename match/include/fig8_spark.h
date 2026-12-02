/* fig8_spark.h: the sparks the figure-eight controller fires from its sides (match/src/fig8_spark.c): a spark's work is
   0xA4 bytes (its task header before it), on list 4; its hit object is at +0x64 (team by the side bit). */
#ifndef FIG8_SPARK_H
#define FIG8_SPARK_H

#include "sdk.h"
#include "collide.h"

typedef struct Fig8Spark {
    Uint8 unk_00;
    Uint8 unk_01;                   /* +0x01: 0 at make */
    Uint8 ship;                     /* +0x02: the ship nearest its place (aim_player_index at make) */
    Uint8 flip;                     /* +0x03: the make's kind bit 0: drawn with 0x10000 added to its flags */
    Uint8 flag_04;                  /* +0x04: 0 at make; nonzero draws its two sprites (the glow) */
    Uint8 side_bit;                 /* +0x05: the make's kind bit 7 */
    Uint16 timer;                   /* +0x06: 0 at make */
    void *owner;                    /* +0x08: the figure-eight controller's work */
    Float speed;                    /* +0x0C: the make's speed */
    Float size;                     /* +0x10: the make's size */
    Float pos[3];                   /* +0x14: its place (copied from the make's place) */
    Sint32 angle_z;                 /* +0x20: 0 at make (njRotateZ in the draw) */
    Sint32 angle_y;                 /* +0x24: the make's value: the draw's njRotateY, and the sprites' angle */
    Float half_speed;               /* +0x28: the speed times a half */
    Uint8 pad_2c[0xC];
    Sint32 turn;                    /* +0x38: 0 at make: its update's turn step (fig8_spark_step.h) */
    Uint8 pad_3c[4];
    Float from_ship[4];             /* +0x40: the ship's +0x60, +0x64, +0x68 (floats) at make, then 0 */
    Uint32 sprite_flags;            /* +0x50: (4 or 7) << 16 | 0x1800000 (by the hit object's bit 0) */
    Uint32 sprite_id;               /* +0x54: 0x10708 at make */
    Float scale_x, scale_y;         /* +0x58, +0x5C: 1.25 at make */
    Float scale;                    /* +0x60: its scale (set by its update) */
    HitObj hit;                     /* +0x64: its hit object (obj_init, team 0x35 or 0x36) */
} Fig8Spark;

void fig8_spark_make(void *owner, Uint8 kind, Float *place, Sint32 value, Float speed, Float size); /* 8C0C9D24 */
void fig8_spark_draw(void *work);                                                               /* 8C0C983C */

#endif

/* wheel_shot.h: a shot flung from the boss wheel's arm (match/src/wheel_shot.c; made by FUN_8c0bb9f8, not named yet): a
   task on list 3 (work 0x88) that follows the wheel's place on its angle (wheel_shot_place), is drawn there (wheel_shot_draw)
   and is updated by its phase (wheel_shot_update). Its object at +0x28 is what obj_model_draw, hit_list_add, kill_fx and
   stage_bar_set take. */
#ifndef WHEEL_SHOT_H
#define WHEEL_SHOT_H

#include "sdk.h"
#include "boss_wheel.h"

typedef struct WheelShot {
    Uint8 hit;                      /* +0x00: obj_model_draw's result; 0 (drawn) puts the shot in side 3 for hits */
    Uint8 pad_01[3];
    Float x, y;                     /* +0x04, +0x08: its place (wheel_shot_place) */
    Float z;                        /* +0x0C: its depth (0 at make); the draw takes it less the camera's distance */
    Float vx, vy;                   /* +0x10, +0x14: its place's change (the old place, then the new minus it) */
    Uint8 pad_18[8];
    Sint32 angle;                   /* +0x20: its angle: the wheel's turn plus off */
    Uint8 pad_24[4];
    Uint16 obj_flags;               /* +0x28: the object's flags (draw bits 0x82 and the like; 0xFF7D clears them) */
    Uint8 obj_2a;                   /* +0x2A: an object byte: bit 0 picks the wisp's kind */
    Uint8 pad_2b[5];
    Uint16 timer;                   /* +0x30: frames until its phase (the object's timer); 0: the shot goes off */
    Uint8 pad_32[2];
    Uint8 sect;                     /* +0x34: the object's stage section (stage_bar_set's ev + 0xC) */
    Uint8 pad_35[0x33];
    BossWheel *wheel;               /* +0x68: the wheel it flies from */
    Uint8 count;                    /* +0x6C: counts while stage flag 4 is set; sets the wisp's wait (12 a count) */
    Uint8 phase;                    /* +0x6D: 0 opening (radius to 12.5), 1 flying (wisps), 2 closing (radius to 7.5) */
    Uint8 wait;                     /* +0x6E: the frames left before the next wisp */
    Uint8 pad_6f;
    Uint16 t70;                     /* +0x70: the phase's frames */
    Uint8 pad_72[2];
    Float far[2];                   /* +0x74, +0x78: the place 6.25 further out along the angle */
    Uint8 pad_7c[4];
    Float r;                        /* +0x80: the radius from the wheel's place */
    Sint32 off;                     /* +0x84: the offset of its angle from the wheel's turn */
} WheelShot;

void wheel_shot_draw(void *work);           /* 8C0BB648 */
void wheel_shot_place(WheelShot *s);        /* 8C0BB6E8 */
void wheel_shot_update(void *work);         /* 8C0BB7A4 */

#endif

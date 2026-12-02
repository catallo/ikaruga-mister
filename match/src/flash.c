/* flash.c: a flash: a sprite that brightens, holds, then fades (its colour bytes, its step), moving on at its speed
   and turning; see flash.h */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "camera.h"
#include "track.h"
#include "flash.h"

extern Uint32 rand16(void);                             /* 8C079530 */
extern TrackStep DAT_8c0e0634[];                        /* 8C0E0634: the flash's track */
extern void FUN_8c07b244(Float dz, Uint32 flags, Uint32 id, NJS_POINT2 *scale, Sint32 ang);   /* 8C07B244 (dz in fr4) */

/* 8C08B864: a flash's update: its colour up (state 0), holds (state 1), then down (state 2, ends at the bottom);
   then its track, size, place, speed and turn */
void flash_update(void *work)
{
    Flash *f = work;
    Uint16 n;

    if (f->state == 0) {
        if (f->colour[0] < 0xFF - f->step) {
            f->colour[0] = f->colour[0] + f->step;
        } else {
            f->colour[0] = 0xFF;
            f->step = (rand16() & 7) + 2;
            f->state = f->state + 1;
        }
    } else if (f->state == 1) {
        n = f->count;
        f->count = n + 1;
        if (f->time < n) {
            f->state = f->state + 1;
        }
    } else if (f->state == 2) {
        if (f->colour[0] <= f->step) {
            task_end(f);
            return;
        }
        f->colour[0] = f->colour[0] - f->step;
    }
    track_step(&f->track);
    f->size_x = f->size_x * 1.005f;
    f->size_y = f->size_x;
    f->pos.x = f->pos.x + f->vel.x;
    f->pos.y = f->pos.y + f->vel.y;
    f->pos.z = f->pos.z + f->vel.z;
    f->vel.x = f->vel.x * f->drag;
    f->vel.y = f->vel.y * f->drag;
    f->vel.z = f->vel.z * f->drag;
    f->angle = f->angle + f->spin;
}

/* 8C08B774: a flash's draw: its colour, then its sprite at its place (in front of the camera, or at its own place
   with flag 0x10), the sprite's flags with 0x1000000 when the flags' bit 1 is set */
void flash_draw(void *work)
{
    Flash *f = work;
    Uint32 extra;

    njPushMatrixEx();
    extra = (f->flags & 2) != 0 ? 0x1000000 : 0;
    draw_color_b = (Uint32)f->colour[0] << 24 | (Uint32)f->colour[1] << 16 | (Uint32)f->colour[2] << 8 |
                   (Uint32)f->colour[3];
    if ((f->flags & 0x10) == 0) {
        njTranslate(0, f->pos.x, f->pos.y, f->pos.z - (Float)DAT_8c1e7e90->dist);
        FUN_8c07b244(f->dz, extra | 0x10880002, f->track.value, (NJS_POINT2 *)&f->size_x, f->angle);
    } else {
        njTranslateEx(&f->pos);
        sprite_draw_3d(extra | 0x10880102, f->track.value, (NJS_POINT2 *)&f->size_x, f->angle);
    }
    njPopMatrixEx();
}

/* 8C08B98C: makes a flash (task 8C08B864/8C08B774, work 0x4C, list 4, or 0 with flag 0x10) at pos, moving at vel
   (or still), turning by spin from angle; its colour bytes: 0xFF with flags bit 0 (else 0); step: its colour's
   change a frame (0: random); time: its hold (0: random). dz (fr4), drag (fr5) and size (fr6) as in bullet_create */
void flash_create(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel, Sint32 angle, Sint32 spin, Uint8 step,
                  Uint16 time, Float dz, Float drag, Float size)
{
    Flash *f;
    Uint8 k;

    f = task_create(flash_update, flash_draw, 0x4C, (flags & 0x10) == 0 ? 4 : 0);
    if (f != 0) {
        f->flags = flags;
        f->pos = *pos;
        f->dz = dz;
        if (vel == 0) {
            f->vel.x = 0.0f;
            f->vel.y = 0.0f;
            f->vel.z = 0.0f;
        } else {
            f->vel = *vel;
        }
        f->drag = drag;
        f->size_x = size;
        f->size_y = size;
        f->angle = angle;
        f->spin = spin;
        track_start(&f->track, DAT_8c0e0634);
        f->state = 0;
        f->count = 0;
        k = (flags & 1) != 0 ? 0xFF : 0;
        f->colour[0] = 0;
        f->colour[1] = k;
        f->colour[2] = k;
        f->colour[3] = k;
        if (step == 0) {
            f->step = (rand16() & 7) + 0xF;
        } else {
            f->step = step;
        }
        if (time == 0) {
            f->time = (rand16() & 0xF) + 0xF;
        } else {
            f->time = time;
        }
    }
}

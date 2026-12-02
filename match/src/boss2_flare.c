/* boss2_flare.c: the second boss's flares: a sprite pair at one of its points (boss2_flare_create), drawn a little
   nearer than the view by the camera's distance (boss2_flare_draw); it fades in, holds about a second, fades out
   and ends (boss2_flare_update). boss2_mix is the value the boss's own routine eases from -16384 to -65000 by t. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
#include "boss2_flare.h"

/* 8C0A5344: a flare's draw: its sprite at its place (scaled by its size) and, by its kind, two more sprites (0x11603
   and 0x11604, or 0x11605 and 0x11606); draw_color_a's alpha is the flare's */
void boss2_flare_draw(void *work)
{
    Boss2Flare *f = work;

    njPushMatrixEx();
    njTranslate(0, f->pos.x, f->pos.y, f->pos.z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = f->alpha;
    sprite_draw_here_z(1.0017f, 0x20000000, 0x11700, (NJS_POINT2 *)&f->size, 0);
    if (f->kind == 0) {
        sprite_draw_here_z(1.0019f, 0x24000000, 0x11603, 0, 0);
        sprite_draw_here_z(1.0019f, 0x24000000, 0x11604, 0, 0);
    } else {
        sprite_draw_here_z(1.0019f, 0x24000000, 0x11605, 0, 0);
        sprite_draw_here_z(1.0019f, 0x24000000, 0x11606, 0, 0);
    }
    njPopMatrixEx();
}

/* 8C0A5450: a flare's update: state 0 raises its alpha by 0x11 a frame (then state 1), 1 holds for 61 frames (the
   timer counts up), 2 lowers the alpha and ends the task when it is 0; its size falls 0.05 a frame to 1 */
void boss2_flare_update(void *work)
{
    Boss2Flare *f = work;

    switch (f->state) {
    case 0:
        if (f->alpha < 0xFF) {
            f->alpha = f->alpha + 0x11;
        } else {
            f->state = 1;
        }
        break;
    case 1:
        if (f->timer > 0x3C) {
            f->state = f->state + 1;
        }
        f->timer = f->timer + 1;
        break;
    case 2:
        if (f->alpha == 0) {
            task_end(f);
            return;
        }
        f->alpha = f->alpha - 0x11;
        break;
    }
    if (f->size > 1.0f) {
        f->size = f->size - 0.05f;
        f->size_out = f->size;
    }
}

/* 8C0A54E0: makes a flare (task boss2_flare_update, draw boss2_flare_draw, 0x1C, list 4) of the kind at the point
   pos (3 floats), size 2.0 */
void boss2_flare_create(Uint8 kind, NJS_POINT3 *pos)
{
    Boss2Flare *f = task_create(boss2_flare_update, boss2_flare_draw, 0x1C, 4);

    if (f == 0) {
        return;
    }
    f->state = 0;
    f->timer = 0;
    f->alpha = 0;
    f->kind = kind;
    f->size = 2.0f;
    f->size_out = 2.0f;
    f->pos.x = pos->x;
    f->pos.y = pos->y;
    f->pos.z = pos->z;
}

/* 8C0A5544: (int)(t * -65000 + (1 - t) * -16384), by a float in fr4: the value the boss's routine takes from it */
Sint32 boss2_mix(Float t)
{
    return (Sint32)(t * -65000.0f + (1.0f - t) * -16384.0f);
}

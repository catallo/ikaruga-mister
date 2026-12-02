/* fig8_arm.c: the figure-eight's arm bolts (fig8_arm.h): a bolt turns about its centre with its radius growing
   (fig8_arm_update), ends when it is hit, absorbed or out of view or the stage stops the bolts, and is drawn as a sprite
   at its place, blinking as its radius falls under 12.5 (fig8_arm_draw). */
#include "sdk.h"
#include "task.h"
#include "absorb.h"
#include "debris.h"
#include "collide.h"
#include "sprite.h"
#include "camera.h"
#include "fig8_arm.h"

extern Uint8 stage_state_q[];                   /* 8C1E7D24: the stage's state (byte 0x2C: bit 1 stops the bolts) */
extern Sint32 g_frame;                          /* 8C174E00: frames run */

/* 8C0CC214: an arm bolt's update: in view (the box grown by its margin), a bolt that was hit or absorbed ends with a
   puff or debris; a stage that stops the bolts (bit 1) ends it with debris; else it turns on, its place and its motion
   found, and its frame goes up each second tick. Out of view it ends. */
void fig8_arm_update(void *work)
{
    Fig8Arm *a = work;
    Float m = a->margin;

    if (-30.0f - m <= a->x && a->x <= m + 30.0f && -40.0f - m <= a->y && a->y <= m + 40.0f) {
        if (a->hit.hp == 0) {
            absorb_puff_one((AbsorbSrc *)a);
            task_end(a);
            return;
        }
        if (a->hit.flag != 0 || (stage_state_q[0x2C] & 2) != 0) {
            debris_burst((Debris *)a);
            task_end(a);
            return;
        }
        a->px = a->x;
        a->py = a->y;
        a->radius = a->radius + a->radius_step;
        a->angle = a->angle + a->angle_step;
        a->x = a->radius * njSin(a->angle) + a->cx;
        a->y = a->radius * njCos(a->angle) + a->cy;
        a->px = a->x - a->px;
        a->py = a->y - a->py;
        {
            Uint8 was = a->counter;

            a->counter = was + 1;
            if ((was & 1) == 0) {
                return;
            }
        }
        a->frame = a->frame + 1;
        a->frame = a->frame & 3;
        return;
    }
    task_end(a);
}

/* 8C0CC0C0: an arm bolt's draw: in view, its matrix at its place (less the camera's distance), its sprite at its depth
   (flickering by 5e-5 a frame, the side's parity deciding which way), with its frame and angle; under radius 12.5 it
   is drawn only on alternate frames (the side's parity); its hit object is listed while it is drawn */
void fig8_arm_draw(void *work)
{
    Fig8Arm *a = work;
    Sint32 vis = 1;

    if (-30.0f <= a->x && a->x <= 30.0f && -40.0f <= a->y && a->y <= 40.0f) {
        njPushMatrixEx();
        njTranslate(0, a->x, a->y, a->z - (Float)DAT_8c1e7e90->dist);
        if (a->radius < 12.5f) {
            if ((a->hit.team & 1) == 0) {
                vis = (g_frame & 1) ^ 1;
            } else {
                vis = g_frame & 1;
            }
        }
        if (vis != 0) {
            Float depth = a->depth;

            if ((a->hit.team & 1) != 0) {
                depth = depth + ((g_frame & 1) != 0 ? -5e-5f : 5e-5f);
            } else {
                depth = depth + ((g_frame & 1) != 0 ? 5e-5f : -5e-5f);
            }
            sprite_draw_here_z(depth, ((a->hit.team & 1) == 0 ? 0x10000 : 0) | 0x800000,
                               (Uint32)(a->sprite + a->frame), 0, a->draw_angle);
            hit_list_add(4, &a->hit);
        }
        njPopMatrixEx();
    }
}

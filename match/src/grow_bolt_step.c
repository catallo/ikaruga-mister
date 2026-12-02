/* grow_bolt_step.c: a grow bolt's update and draw (grow_bolt_step.h): it moves by its speed, its sprite turns through
   eight frames, it fades after its time and is gone at the field's edge or when it is hit */
#include "sdk.h"
#include "model.h"
#include "sprite.h"
#include "collide.h"
#include "task.h"
#include "camera.h"
#include "grow_bolt_step.h"

extern Sint32 area_probe(void);              /* 8C08B1E4 */
extern void absorb_puff_create(void *work, Sint32 n);    /* 8C090BD8 */
extern void debris_burst(void *work);        /* 8C09093C */
extern Uint8 stage_state_q[];                /* 8C1E7D24: the stage's state (byte 0x2C: bit 1 stops the bolts) */
extern Uint32 g_frame_run;                   /* 8C174E04: the frame counter (its bit 0 picks the size) */

/* 8C0C9F54: a grow bolt's update: it is ended when it is out of the field (its place, with its bound, past 30 by 40),
   when its hit points are gone (absorb_puff_create 2) or, with its time out, when the area is hit or the stage stops
   it (debris_burst); else it moves by its speed, its sprite's frame turns, its size turns, and its alpha falls after its
   time */
void grow_bolt_update(void *work)
{
    GrowBoltWork *w = work;

    if (w->x < -30.0f - w->bound || w->bound + 30.0f < w->x ||
        w->y < -40.0f - w->bound || w->bound + 40.0f < w->y) {
        task_end(w);
        return;
    }
    if (w->hit.hp == 0) {
        absorb_puff_create(w, 2);
        task_end(w);
        return;
    }
    if (area_probe() == 0 && w->hit.flag == 0 && (stage_state_q[44] & 2) == 0) {
        w->x = w->x + w->vel[0];
        w->y = w->y + w->vel[1];
        if ((w->unk_62 & 1) == 0) {
            w->sprite = 0x11000 + w->counter;
            w->counter = w->counter + 1;
            w->counter = w->counter & 7;
        }
        if ((w->hit.team & 1) != 0) {
            w->size = (g_frame_run & 1) ? 1.0003f : 1.0002f;
        } else {
            w->size = (g_frame_run & 1) ? 1.0002f : 1.0003f;
        }
        if (w->unk_62 > w->param6) {
            if (w->frame <= 15) {
                task_end(w);
                return;
            }
            w->frame = w->frame - 15;
        }
        w->unk_62 = w->unk_62 + 1;
    } else {
        debris_burst(w);
        task_end(w);
    }
}

/* 8C0C9EAC: a grow bolt's draw: its matrix at its place (less the camera's distance), its sprite with its alpha (the
   frame), and, once its alpha is full (0xFF), its hit on the list (with its angle) */
void grow_bolt_draw(void *work)
{
    GrowBoltWork *w = work;

    njPushMatrixEx();
    njTranslate(0, w->x, w->y, w->unk_08 - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = w->frame;
    sprite_draw_here_z(w->size, w->flags, w->sprite, 0, w->kind);
    if (w->frame == 0xFF) {
        njRotateZ(0, w->kind);
        hit_list_add(4, &w->hit);
    }
    njPopMatrixEx();
}

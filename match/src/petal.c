/* petal.c: a petal of a hub (petal.h): its make, its update and its draw, and its place (petal_move) */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "collide.h"
#include "bullet.h"
#include "ikmath.h"
#include "model.h"
#include "motion.h"
#include "area.h"
#include "hub.h"
#include "petal.h"

/* 8C0B5570: the petal's place: the point polar_point gives at its radius (negated) and its hub's angle, plus the
   owner's place */
void petal_move(Petal *w)
{
    polar_point(-w->radius, w->hub->angle, &w->pos);
    w->pos.x = w->pos.x + w->hub->owner->pos.x;
    w->pos.y = w->pos.y + w->hub->owner->pos.y;
    w->pos.z = w->pos.z + w->hub->owner->pos.z;
}

/* 8C0B5514: the petal's draw (task petal_draw, list 1): its model at its radius on the hub's matrix, with the motion
   at its frame */
void petal_draw(void *work)
{
    Petal *w = work;

    njPushMatrixEx();
    njSetMatrix(0, &w->hub->matrix);
    njTranslate(0, 0.0f, 0.0f, w->radius);
    model_draw_motion(w->frame, 1, 0x40004, 0);
    njPopMatrixEx();
}

/* 8C0B55CC: the petal's update (task petal_update, list 1). Ends with its hub, and bursts (8 bullets, its place
   pushed 5 out) when the owner is done. Else state 0 opens its radius from 0 to its from over the phase's half
   turn (then state 1); state 1 starts the motion and goes on to state 2 when the owner's level is 10 or less and
   the game's flag is set; state 2 turns its phase by its speed and sets its radius. Then it moves, and when the
   owner is on its box is turned by the hub's angle and placed */
void petal_update(void *work)
{
    Petal *w = work;
    Hub *h = w->hub;
    RingOwner *owner = h->owner;
    Uint8 level;
    Sint32 lim;
    Float f;
    NJS_POINT3 zero;

    if (((Task *)h - 1)->dying != 0) {
        task_end(w);
        return;
    }
    if (owner->done != 0) {
        w->pos.z = w->pos.z + 5.0f;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        bullet_burst_b(&w->pos, &zero, 8, 1.0f, 1.0f);
        task_end(w);
        return;
    }
    if (w->state == 0) {
        w->phase = w->phase + 0x100;
        if (w->phase < 0x8000) {
            f = njCos(w->phase) * 0.5f + 0.5f;
            w->radius = w->lo * f + w->from * (1.0f - f);
        } else {
            w->radius = w->from;
            w->base = w->from;
            w->phase = 0x8000;
            w->state = w->state + 1;
        }
    } else if (w->state == 1) {
        motion_step(0, 0x40004, 0, &w->frame, 1.0f);
        if (*(Uint8 *)0x8C174E18 != 0 && owner->reach <= 10) {
            w->speed = 0x80;
            w->state = w->state + 1;
        }
    } else if (w->state == 2) {
        level = owner->reach;
        if (level < 3) {
            lim = 0x100;
        } else if (level < 7) {
            lim = 0x80;
        } else {
            lim = 0x40;
        }
        if (w->speed < lim) {
            w->speed = w->speed + 1;
        }
        w->phase = w->phase + w->speed;
        f = njCos(w->phase) * 0.5f + 0.5f;
        w->radius = w->to * f + w->base;
    }
    petal_move(w);
    if (owner->on != 0) {
        area_rotate((Area *)&w->box, (Float *)0x8C0F36F4, h->angle);
        area_add((Float *)&w->pos, (Area *)&w->box);
    }
}

/* 8C0B5794: makes a petal on the hub (task petal_update, draw petal_draw, list 1, work 0x6C): its radius opens to
   from (+0x14), and its state 2 radius amplitude is to (+0x1C); its box is the table's points, placed, and it is
   moved once */
Petal *petal_make(Hub *hub, Float from, Float to)
{
    Petal *w = task_create(petal_update, petal_draw, 0x6C, 1);
    Sint32 i;

    if (w != 0) {
        w->hub = hub;
        w->lo = 0.0f;
        w->radius = 0.0f;
        w->from = from;
        w->to = to;
        w->frame = 0.0f;
        w->state = 0;
        w->phase = 0;
        for (i = 0; i < 8; i++) {
            ((Uint32 *)w->pts)[i] = ((Uint32 *)0x8C0F36F4)[i];
        }
        box_init(&w->box, w->pts, 4);
        petal_move(w);
    }
    return w;
}

/* lamp_update.c: a lamp's update (lamp_update.h): it flies on at its speed; it bursts (debris_burst, task_end) when it
   is past 30 units, out of the field, in an area by a probe, or when the stage flag says so or its side byte is set;
   when its hit points are gone it is absorbed (absorb_puff_one) and ends. lamp_make starts one. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "ikmath.h"
#include "area.h"
#include "absorb.h"
#include "debris.h"
#include "script.h"
#include "lamp_update.h"

extern void lamp_draw(void *work);             /* 8C0B5CD8: the lamp's draw (lamp.c) */
extern HitPart DAT_8c0f3774[];                 /* 8C0F3774: the lamp's hit parts (both bounds) */
extern Float DAT_8c0f377c[];                   /* 8C0F377C: the lamp's sprite scale */

/* 8C0B5DAC: a lamp's update: out of the field (its edges grown by its margin) or past 30, or its hit points gone,
   it ends (absorbed when the points are gone); else it flies on, its frame counts, and its index steps every other
   frame. It bursts and ends when an area probe finds it, or when its side byte or the stage flag 2 says so. */
void lamp_update(void *work)
{
    LampWork *w = work;
    Float m;
    Uint8 old;

    m = w->margin;
    if (w->pos.x < -30.0f - m || m + 30.0f < w->pos.x || w->pos.y < -40.0f - m || m + 40.0f < w->pos.y) {
        task_end(work);
    } else if (w->hit.hp == 0) {
        absorb_puff_one((AbsorbSrc *)work);
        task_end(work);
    } else {
        w->dist = w->dist + w->speed;
        if (!(w->dist < 30.0f)) {
            debris_burst((Debris *)work);
            task_end(work);
        } else {
            if (area_probe(&w->pos.x) == 0 && area_probe(&w->pos.x) == 0 &&
                area_probe(&w->pos.x) == 0 && area_probe(&w->pos.x) == 0) {
                if (w->hit.flag == 0 && (*((Uint8 *)&stage_state_q + 0x2C) & 2) == 0) {
                    w->pos.x = w->pos.x + w->vel.x;
                    w->pos.y = w->pos.y + w->vel.y;
                    old = w->frame;
                    w->frame = old + 1;
                    if ((old & 1) != 0) {
                        w->index = w->index + 1;
                        w->index = w->index & 3;
                    }
                } else {
                    debris_burst((Debris *)work);
                    task_end(work);
                }
            } else {
                debris_burst((Debris *)work);
                task_end(work);
            }
        }
    }
}

/* 8C0B5F10: makes a lamp at a place (z 0 gives the depth 1.0005) flying at a speed on an angle (polar_point, through
   the identity matrix), its hit object of the team (hit points 1, power 1); the sprite 0x10404 with its scale. Returns
   the work, or 0 when there is no task */
LampWork *lamp_make(Uint32 team, Float *pos, Sint32 angle, Float speed)
{
    LampWork *w;
    NJS_POINT3 vel;

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(speed, angle, &vel);
    njPopMatrixEx();
    w = task_create(lamp_update, lamp_draw, 0x7C, 4);
    if (w != 0) {
        w->pos.x = pos[0];
        w->pos.y = pos[1];
        w->pos.z = 0.0f;
        if (pos[2] == 0.0f) {
            w->depth = 1.0005f;
        } else {
            w->depth = pos[2];
        }
        w->vel.x = vel.x;
        w->vel.y = vel.y;
        w->vel.z = vel.z;
        w->margin = 0.0f;
        w->dist = 0.0f;
        w->speed = speed;
        w->index = 0;
        w->frame = 0;
        w->angle = angle;
        w->sprite = 0x10404;
        w->scale = DAT_8c0f377c;
        obj_init(&w->hit, team, 1, 1, DAT_8c0f3774, DAT_8c0f3774);
        if (w->scale == 0) {
            w->flags = 0;
        } else {
            w->flags = 2;
        }
        w->flags = w->flags | ((w->hit.team & 1) == 0) << 16 | 0x800000;
    }
    return w;
}

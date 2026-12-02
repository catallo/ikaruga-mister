/* ring_bolt.c: a bolt of a ring (ring_bolt.h): made with its length, top speed and speed up, it slows and grows its sprite,
   then turns to aim at the ships and shrinks it, then speeds up to its top, moving on by its velocity each frame. */
#include "sdk.h"
#include "task.h"
#include "object.h"
#include "collide.h"
#include "sprite.h"
#include "camera.h"
#include "absorb.h"
#include "debris.h"
#include "aim.h"
#include "ring_bolt.h"

extern void polar_point(Float length, Sint32 angle, Float *out);   /* 8C0796E0 */
extern Float rand_f(void);                                          /* 8C07954C: -1 to 1 */
extern HitPart DAT_8c114714[];              /* 8C114714: the bolt's two bounds of parts (not yet named) */
extern Uint8 stage_state_q[];               /* 8C1E7D24: the stage's state (byte 0x2C: bit 1 stops the bolts) */
extern Sint32 g_frame;                      /* 8C174E00: frames run */

/* 8C0CC5C4: a ring bolt's update: out of view (the box grown by its margin) it ends; absorbed (hp 0) it ends with a
   puff; hit (flag) or the stage's bit 1 ends it with debris. Else its state: 0 slows its length and grows its sprites
   (the first to 0.6, then, at a length under 0.1, state 1); 1 aims at the ships and shrinks the first sprite to 0.15
   (then state 2); 2 speeds up by its step to its top. Then it moves on by its velocity */
void ring_bolt_update(void *work)
{
    RingBolt *w = work;
    Float m = w->margin;

    if (w->x < -30.0f - m || m + 30.0f < w->x || w->y < -40.0f - m || m + 40.0f < w->y) {
        task_end(w);
        return;
    }
    if (w->hit.hp == 0) {
        absorb_puff_one((AbsorbSrc *)w);
        task_end(w);
        return;
    }
    if (w->hit.flag != 0 || (stage_state_q[0x2C] & 2) != 0) {
        debris_burst((Debris *)w);
        task_end(w);
        return;
    }
    if (w->state == 0) {
        w->length = w->length * 0.925f;
        if (w->spot < 0.75f) {
            w->spot = w->spot + 0.05f;
        }
        if (w->size[0] >= 0.6f) {
            if (w->length < 0.1f) {
                w->length = 0.0f;
                w->state++;
            }
        } else {
            w->size[0] = w->size[0] + 0.0125f;
            w->size[1] = w->size[1] + 0.0125f;
        }
    } else if (w->state == 1) {
        if (w->size[0] <= 0.15f) {
            w->state++;
        } else {
            w->size[0] = w->size[0] - 0.05f;
        }
        w->angle = aim_angle(2, (Float *)w);
    } else if (w->state == 2) {
        if (w->length < w->top) {
            w->length = w->length + w->step;
            if (w->top < w->length) {
                w->length = w->top;
            }
        }
    }
    polar_point(w->length, w->angle, w->vel);
    w->x = w->x + w->vel[0];
    w->y = w->y + w->vel[1];
}

/* 8C0CC480: a ring bolt's draw: its matrix at its place (less the camera's distance), its first sprite at its size
   (times a flicker of 1 to 1.125) with its depth flickering by 5e-5 a frame (the team's parity deciding which way) and its
   angle; its second sprite at its spot's size; its hit object is listed while it is not in state 0 */
void ring_bolt_draw(void *work)
{
    RingBolt *w = work;
    NJS_POINT2 vec;
    Float s;
    Float depth;

    njPushMatrixEx();
    njTranslate(0, w->x, w->y, w->z - (Float)DAT_8c1e7e90->dist);
    s = rand_f() * 0.125f + 1.0f;
    vec.x = w->size[0] * s;
    vec.y = w->size[1] * s;
    depth = w->depth;
    if ((w->hit.team & 1) != 0) {
        depth = depth + ((g_frame & 1) != 0 ? -5e-5f : 5e-5f);
    } else {
        depth = depth + ((g_frame & 1) != 0 ? 5e-5f : -5e-5f);
    }
    sprite_draw_here_z(depth, w->flags, 0x10a00, &vec, w->angle);
    vec.x = w->spot * s;
    vec.y = w->spot * s;
    sprite_draw_here(w->sprite, 0x10a02, &vec, 0);
    if (w->state != 0) {
        hit_list_add(4, &w->hit);
    }
    njPopMatrixEx();
}

/* 8C0CC7A0: makes a ring bolt at place (x, y), its length, top speed and step, its hit object of team kind (hp 1, power 1),
   its sprites by its team, its direction the angle. Its velocity is polar_point of the length and the angle, read before
   the angle is set (the work's old value, as the game does). Returns the bolt, or 0 when there is no task */
RingBolt *ring_bolt_make(Float length, Float top, Float step, Uint32 kind, Float *place, Sint32 angle)
{
    RingBolt *w = task_create(ring_bolt_update, ring_bolt_draw, 0x88, 4);

    if (w != 0) {
        w->x = place[0];
        w->y = place[1];
        w->z = 0.0f;
        w->depth = 1.0005f;
        w->margin = 0.0f;
        obj_init(&w->hit, (Uint8)kind, 1, 1, DAT_8c114714, DAT_8c114714);
        w->flags = (((w->hit.team & 1) == 0) ? 0x10000 : 0) | 0x800000;
        w->sprite = (((w->hit.team & 1) == 0) ? 4 : 7) << 16 | 0x1800000;
        w->length = length;
        njPushMatrixEx();
        polar_point(w->length, w->angle, w->vel);
        njPopMatrixEx();
        w->vel[2] = 0.0f;
        w->top = top;
        w->step = step;
        w->state = 0;
        w->size[1] = 0.0f;
        w->size[0] = 0.0f;
        w->spot = 0.0f;
        w->angle = angle;
    }
    return w;
}

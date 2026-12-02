/* homer_fx.c: the homing shot's draw and update (homer.c makes it): a bolt drawn as a sprite stretched along its heading (to the shot it is linked to,
   when it has one), flickering, throwing sparks; it flies on by its speed and ends off the field, or in a burst when it
   is hit, when its owner is gone or on a stage flag, or, when it was shot, as bullets absorbed by the ship nearer it. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "sprite.h"
#include "ikmath.h"
#include "object.h"
#include "player_update.h"
#include "debris.h"
#include "absorb.h"
#include "homer.h"

extern Uint8 DAT_8c1e7d50;                          /* 8C1E7D50: a stage flag (bit 1: bursts) */
extern Uint32 rand16(void);                         /* 8C079530 */
extern Float rand_f(void);                          /* 8C07954C */
extern void hit_list_add(Sint32 side, HitObj *o);   /* 8C08A5E4 */

/* the spark's part of a homer's work (+0x88) */
typedef struct HomerFlash {
    NJS_POINT3 pos;                 /* +0x88: where the spark is: a random point about the shot, turned by its angle */
    Float scale[2];                 /* +0x94: its size, halved each frame */
    Sint32 angle;                   /* +0x9C: a random angle each frame */
} HomerFlash;
#define FL(h) ((HomerFlash *)(h)->unk_88)

/* 8C092114: a homing shot's draw: the heading and length from its links (between them, or to its own place: length by 11, or
   5.5 when it has one link missing), its sprite at its place stretched, its hit object in list 4; then its spark */
void homer_draw(void *work)
{
    Homer *s = work;
    Homer *a, *b;
    Float k, dx, dy;
    Uint32 id;

    k = 11.0f;
    a = (Homer *)s->target;
    id = s->flick;
    if (a == 0) {
        k = 5.5f;
        a = s;
    }
    b = (Homer *)s->unk_a8;
    if (b == 0) {
        k = 5.5f;
        b = s;
    }
    if (a != b) {
        dx = a->x - b->x;
        dy = a->y - b->y;
        s->angle = (Sint32)(atan2f(-dx, dy) * 10430.381f);
        s->reach = njSqrt(dx * dx + dy * dy) / k;
    }
    njPushMatrixEx();
    njTranslate(0, s->x, s->y, s->unk_08 - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(s->size, s->flags, id, (NJS_POINT2 *)&s->spin, s->angle);
    njRotateZ(0, s->angle);
    njScale(0, 1.0f, s->reach, 1.0f);
    hit_list_add(4, &s->hit);
    njPopMatrixEx();
    if (s->unk_80 != 0) {
        njPushMatrixEx();
        njTranslate(0, FL(s)->pos.x, FL(s)->pos.y, FL(s)->pos.z - (Float)DAT_8c1e7e90->dist);
        ((Uint8 *)&draw_color_a)[3] = s->unk_81[0];
        sprite_draw_here_z(1.001f, s->trail_col, 0x10900, (NJS_POINT2 *)FL(s)->scale, FL(s)->angle);
        njPopMatrixEx();
    }
}

/* 8C0922C4: a homing shot's update: it ends off the field (30 by 40 beyond its margin); shot (hp 0) it is put in front of the
   ship on its side (5.25 away, turned by its angle to the ship) and gives the absorbed bullets; its owner ending, a hit
   or a stage flag burst it; a link that ended is dropped; else it flies on, its sprite and size flickering every other
   frame, and now and then (1 in 32) starts a spark that fades over 4 frames */
void homer_update(void *work)
{
    Homer *s = work;
    Float m, ang;
    Uint8 side;
    NJS_POINT3 v, p;

    m = s->bound;
    if (s->x < -30.0f - m || m + 30.0f < s->x || s->y < -40.0f - m || m + 40.0f < s->y) {
        task_end(s);
        return;
    }
    if (s->hit.hp == 0) {
        side = (s->hit.flag & 8) != 0;
        ang = atan2f(-(ships_q[side]->pos[0] - s->x), ships_q[side]->pos[1] - s->y);
        polar_point(5.25f, (Sint32)(ang * 10430.381f) + 0x8000, &v);
        s->x = v.x + ships_q[side]->pos[0];
        s->y = v.y + ships_q[side]->pos[1];
        s->unk_08 = v.z + ships_q[side]->pos[2];
        absorb_puff_create((AbsorbSrc *)s, s->trail_max);
        task_end(s);
        return;
    }
    if (s->owner != 0 && ((Uint8 *)s->owner)[-0x17] != 0) {
        debris_burst((Debris *)s);
        task_end(s);
        return;
    }
    if (s->hit.flag != 0 || (DAT_8c1e7d50 & 2) != 0) {
        debris_burst((Debris *)s);
        task_end(s);
        return;
    }
    if (s->target != 0 && ((Uint8 *)s->target)[-0x17] != 0) {
        s->target = 0;
    }
    if (s->unk_a8 != 0 && ((Uint8 *)s->unk_a8)[-0x17] != 0) {
        s->unk_a8 = 0;
    }
    s->x = s->x + s->vel[0];
    s->y = s->y + s->vel[1];
    s->trail++;
    if ((s->trail & 1) == 0) {
        s->flick = (s->flick_mask & (rand16() >> 12)) + s->flick_base;
        s->spin = s->base * (rand_f() * 0.125f + 1.0f);
        if (rand_f() > 0.0f) {
            s->spin = -s->spin;
        }
    }
    if (s->trail_on == 0) {
        return;
    }
    if (s->unk_80 == 0) {
        if ((rand16() & 0x1F) != 0) {
            return;
        }
        s->unk_80 = 4;
        p.x = s->base * (rand_f() * 1.5f);
        p.y = rand_f() * 5.0f;
        p.z = 0.0f;
        njPushMatrixEx();
        njUnitMatrix(0);
        njRotateZ(0, s->angle);
        njCalcPointEx(&p, &FL(s)->pos);
        njPopMatrixEx();
        FL(s)->pos.x = FL(s)->pos.x + s->x;
        FL(s)->pos.y = FL(s)->pos.y + s->y;
        FL(s)->pos.z = FL(s)->pos.z + s->unk_08;
        FL(s)->scale[1] = FL(s)->scale[0] = s->base * (rand_f() * 0.125f + 1.125f);
        s->unk_81[0] = 0x50;
        FL(s)->angle = rand16();
    } else {
        s->unk_80--;
        if (s->unk_80 != 0) {
            if (s->unk_80 == 1) {
                s->unk_81[0] = 0x50;
            } else if (s->unk_80 == 2) {
                s->unk_81[0] = 0xA0;
            } else if (s->unk_80 == 3) {
                s->unk_81[0] = 0xFF;
            }
            FL(s)->scale[0] = FL(s)->scale[0] * 0.5f;
            FL(s)->scale[1] = FL(s)->scale[1] * 0.5f;
            FL(s)->angle = rand16();
        }
    }
}

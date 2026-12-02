/* boss_piece.c: a piece of the big boss (boss_piece.h): its make (boss_piece_make: at one of the six points, flying at a speed
   on an angle), its update (boss_piece_update) and its draw (boss_piece_draw). */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "sprite.h"
#include "debris.h"
#include "absorb.h"
#include "area.h"
#include "ikmath.h"
#include "script.h"
#include "boss_piece.h"

extern NJS_POINT3 DAT_8c200dfc;             /* 8C200DFC: the big boss's centre (point_to_field, z zero) */
extern HitPart DAT_8c0f6bec[];              /* 8C0F6BEC: a piece's hit parts */
extern NJS_POINT2 DAT_8c0f6bf4;             /* 8C0F6BF4: a piece's scale (its sprite's) */
extern StageCam *DAT_8c1e7e90;              /* 8C1E7E90: the stage camera (its distance at +8) */

/* 8C0BE954: a piece's draw: its sprite at its place (x, y, z less the camera's distance), with its depth, its id (base plus
   frame), flags 0x800000 (plus 2 with a scale, and 0x10000 when its side is 0), its scale and its angle; its hit object on list 4 */
void boss_piece_draw(void *work)
{
    BossPiece *p = work;
    Uint32 flags = 0x800000;

    if (p->scale != 0) {
        flags = flags | 2;
    }
    if ((p->obj.team & 1) == 0) {
        flags = flags | 0x10000;
    }
    njPushMatrixEx();
    njTranslate(0, p->pos.x, p->pos.y, p->pos.z - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(p->depth, flags, p->sprite + p->frame, p->scale, p->angle);
    hit_list_add(4, &p->obj);
    njPopMatrixEx();
}

/* 8C0BE9FC: a piece's update. Outside the playfield past its radius (x beyond 30, y beyond 40): its end. Its hit points gone:
   a puff, and its end. Else, when it is 27.5 or more from the big boss's centre and a probe finds it in an area, or when its
   object is hit or the stage flag 0x2C bit 1 is set: a burst of debris and its end. Otherwise it moves on by its velocity, and
   its frame moves every other frame */
void boss_piece_update(void *work)
{
    BossPiece *p = work;
    Float r = p->radius;
    Uint8 t;
    Sint32 hit;
    Float dx;
    Float dy;

    if (p->pos.x < -30.0f - r || 30.0f + r < p->pos.x || p->pos.y < -40.0f - r || 40.0f + r < p->pos.y) {
        task_end(work);
        return;
    }
    if (p->obj.hp == 0) {
        absorb_puff_one(work);
        task_end(work);
        return;
    }
    dx = p->pos.x - DAT_8c200dfc.x;
    dy = p->pos.y - DAT_8c200dfc.y;
    if (756.25f <= dy * dy + dx * dx) {
        hit = area_probe(&p->pos.x);
    } else {
        hit = 0;
    }
    if (hit == 0 && p->obj.flag == 0 && (stage_state_q.flags[6] & 2) == 0) {
        p->pos.x = p->pos.x + p->vel.x;
        p->pos.y = p->pos.y + p->vel.y;
        t = p->counter;
        p->counter = t + 1;
        if ((t & 1) != 0) {
            p->frame = p->frame + 1;
            p->frame = p->frame & 3;
        }
    } else {
        debris_burst(work);
        task_end(work);
    }
}

/* 8C0BEB30: makes a piece of the big boss (task boss_piece_update, boss_piece_draw, list 4, work 0x74): the point's x and y, its
   depth (its z, or 1.0005 when zero), flying at the speed on the angle (polar_point through the identity matrix); its angle,
   its sprite base 0x10404, its scale, its radius 2.5 and its hit object of the team, hit points 1 */
void boss_piece_make(Sint32 team, NJS_POINT3 *pt, Sint32 angle, Float speed)
{
    NJS_POINT3 v;
    BossPiece *p;

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(speed, angle, &v);
    njPopMatrixEx();
    p = task_create(boss_piece_update, boss_piece_draw, 0x74, 4);
    if (p != 0) {
        p->pos.x = pt->x;
        p->pos.y = pt->y;
        p->pos.z = 0.0f;
        if (pt->z == 0.0f) {
            p->depth = 1.0005f;
        } else {
            p->depth = pt->z;
        }
        p->vel = v;
        p->radius = 2.5f;
        p->frame = 0;
        p->counter = 0;
        p->angle = angle;
        p->sprite = 0x10404;
        p->scale = &DAT_8c0f6bf4;
        obj_init(&p->obj, team, 1, 1, DAT_8c0f6bec, DAT_8c0f6bec);
    }
}

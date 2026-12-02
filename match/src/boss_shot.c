/* boss_shot.c: a shot of the big boss's ring (boss_shot.h): the test of a point near the boss's centre (big_boss_near), its place
   (boss_shot_place), its draw, its update and its make. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "sprite.h"
#include "debris.h"
#include "absorb.h"
#include "piece_fx.h"
#include "ikmath.h"
#include "script.h"
#include "boss_shot.h"

extern NJS_POINT3 DAT_8c200dfc;             /* 8C200DFC: the big boss's centre (point_to_field, z zero) */
extern HitPart DAT_8c0f6be4[];              /* 8C0F6BE4: a shot's hit parts */
extern StageCam *DAT_8c1e7e90;              /* 8C1E7E90: the stage camera (its distance at +8) */

/* 8C0BE6B4: whether a point (x, y at pt) is within 26 of the big boss's centre: the squared distance is under 676 */
Sint32 big_boss_near(Float *pt)
{
    Float dx = pt[0] - DAT_8c200dfc.x;
    Float dy = pt[1] - DAT_8c200dfc.y;

    return dx * dx + dy * dy < 676.0f;
}

/* 8C0BE6D8: a shot's place: its speed out along its heading, from the ring's place: the matrix of the place and the heading,
   and the point (0, speed, 0) through it, which is the shot's place */
void boss_shot_place(BossShot *s)
{
    NJS_POINT3 v;

    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)s->place);
    njRotateZ(0, *s->heading);
    v.x = 0.0f;
    v.y = s->speed;
    v.z = 0.0f;
    njCalcPointEx((NJS_POINT3 *)&v, (NJS_POINT3 *)s);
    njPopMatrixEx();
}

/* 8C0BE620: a shot's draw: its sprite at its place (x, y, z less the camera's distance) with its depth, flags 0x800002 (plus
   0x10000 when its side is 0), its id, its scale and its heading; its hit object on list 4 */
void boss_shot_draw(void *work)
{
    BossShot *s = work;
    Uint32 flags = 0x800002;

    if ((s->obj.team & 1) == 0) {
        flags = flags | 0x10000;
    }
    njPushMatrixEx();
    njTranslate(0, s->pos.x, s->pos.y, s->pos.z - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(s->depth, flags, s->sprite, &s->scale, *s->heading);
    hit_list_add(4, &s->obj);
    njPopMatrixEx();
}

/* 8C0BE744: a shot's update. Its hit points gone: a puff, and its end. Near the big boss's centre: a hit effect at its place
   flying at its velocity (kind 4 for side 0, else 0, with bit 7), and its end. Else, while its ring is alive, its hit object
   is not hit and the stage flag 0x2C bit 1 is clear: its speed up by its accel, its place (boss_shot_place), and every other
   frame its frame on and its scale. Otherwise a burst of debris, and its end */
void boss_shot_update(void *work)
{
    BossShot *s = work;
    Uint16 t;
    Sint32 kind;

    if (s->obj.hp == 0) {
        absorb_puff_one(work);
        task_end(work);
        return;
    }
    if (big_boss_near(&s->pos.x)) {
        if ((s->obj.team & 1) == 0) {
            kind = 4;
        } else {
            kind = 0;
        }
        shot_hit_create(kind | 0x80, &s->pos, &s->vel, 0.4f, 1.001f);
        task_end(work);
    } else if (((Task *)s->owner - 1)->dying == 0 && s->obj.flag == 0 && (stage_state_q.flags[6] & 2) == 0) {
        s->speed = s->speed + s->accel;
        boss_shot_place(s);
        t = s->timer;
        s->timer = t + 1;
        if ((t & 1) == 0) {
            s->frame = s->frame + 1;
            s->frame = s->frame & 7;
            s->sprite = s->frame + 0x11000;
            s->scale.x = 1.25f;
            s->scale.y = 0.325f;
        }
    } else {
        debris_burst(work);
        task_end(work);
    }
}

/* 8C0BE888: makes a shot of a ring (task boss_shot_update, boss_shot_draw, list 4, work 0x8C): its place copied, depth 1.0004,
   no velocity; its owner, its place and heading, its accel and zero speed; its hit object of the team, hit points 1 */
void boss_shot_make(Sint32 team, void *owner, NJS_POINT3 *place, Sint32 *heading, Float accel)
{
    BossShot *s = task_create(boss_shot_update, boss_shot_draw, 0x8C, 4);

    if (s != 0) {
        s->pos = *place;
        s->depth = 1.0004f;
        s->vel.x = 0.0f;
        s->vel.y = 0.0f;
        s->vel.z = 0.0f;
        s->timer = 0;
        s->frame = 0;
        s->owner = owner;
        s->place = place;
        s->heading = heading;
        s->accel = accel;
        s->speed = 0.0f;
        obj_init(&s->obj, team, 1, 1, DAT_8c0f6be4, DAT_8c0f6be4);
    }
}

/* st_enemy.c: an enemy of the ST_OBJ00 bank (bank 4, st_load.c's stage banks), made from a stage record (st_enemy_create):
   its task (st_enemy_update, st_enemy_draw, list 3, work 0x94 with its extra data) with the work of stage_enemy.h's Enemy.
   Its update: its stage event (stage_bar_set); once the event has started it is killed (sparks, two bullets when its
   motion is 1, a sound); else its kind's update runs and, while it lives, its motion steps, its gun and its place are
   worked out, and a bolt it fired makes a follow. Its draw: its model at its place, turned, drawn with its motion. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "obj_draw.h"
#include "model.h"
#include "bullet.h"
#include "collide.h"
#include "follow_fx.h"
#include "motion.h"
#include "sound.h"
#include "spray.h"
#include "stage_bar.h"
#include "ikmath.h"
#include "stage_enemy.h"
#include "body.h"
#include "st_enemy.h"

extern Float rand_f(void);                              /* 8C07954C */
extern Uint32 rand16(void);                             /* 8C079530 */

Float st_enemy_vec[3] = { 0.0f, 2.3f, 0.0f };          /* 8C116E40: the vector the gun and the place are worked out from (copied) */
Float st_enemy_scale[2] = { 0.75f, 0.75f };             /* 8C116E4C: the follow's scale (copied) */
Uint32 st_enemy_tab_a[2] = { 128, 20000 };             /* 8C116E54: part_make's first table (two words) */
Uint32 st_enemy_tab_b[2] = { 128, 40000 };             /* 8C116E5C: part_make's second table (two words) */

/* 8C0D4608: an enemy's update: its stage event (stage_bar_set); when the event has started (its start 0), the enemy is
   killed: its y speed down 0.5, its sparks (kill_fx 0xC2 at 2.0, 7), two bullets when its motion is 1 (each with a random
   speed, angle and spin), and the sound 0xC, then it ends; else its kind's update runs and, when that gives 0 (not ended),
   its motion steps, its gun and its place are worked out, and a bolt it fired makes a follow (scale 0.75) */
void st_enemy_update(void *work)
{
    Enemy *e = work;
    Float vx, vy, size;
    Sint32 ang, spin;

    stage_bar_set(e->ev);
    if (*(Uint16 *)(e->ev + 8) == 0) {
        e->vel.y = e->vel.y - 0.5f;
        kill_fx(0xC2, e->ev, &e->pos, (Uint32)&e->vel, 2.0f, 7);
        if (U8(e->motion) == 1) {
            vx = e->vel.x;
            vy = e->vel.y;
            e->pos.x = e->pos.x - 5.0f;
            e->vel.x = rand_f() * 0.125f + e->vel.x;
            e->vel.y = rand_f() * 0.25f + e->vel.y;
            size = rand_f();
            ang = rand16();
            spin = (rand16() & 0x1FF) - 0x100;
            bullet_create(0x82, &e->pos, &e->vel, ang, spin, 0.0f, 0.95f, 1.75f + 0.25f * size);
            e->pos.x = e->pos.x + 10.0f;
            e->vel.x = rand_f() * 0.125f + vx;
            e->vel.y = rand_f() * 0.25f + vy;
            size = rand_f();
            ang = rand16();
            spin = (rand16() & 0x1FF) - 0x100;
            bullet_create(0x82, &e->pos, &e->vel, ang, spin, 0.0f, 0.95f, 1.75f + 0.25f * size);
        }
        snd_shot_play(&e->pos, 0xC);
        task_end(e);
    } else {
        if (e->kind_update(e) == 0) {
            Float vec[3];

            vec[0] = st_enemy_vec[0];
            vec[1] = st_enemy_vec[1];
            vec[2] = st_enemy_vec[2];
            motion_step(U8(e->mflags), 0x40000, U8(e->motion), &e->frame, e->scale);
            njPushMatrixEx();
            njTranslate(0, e->pos.x, e->pos.y, 0.0f);
            njRotateZ(0, e->ay);
            njCalcPointEx((NJS_POINT3 *)vec, &e->pt);
            njTranslate(0, rand_f(), 0.0f, 0.0f);
            njCalcPointEx((NJS_POINT3 *)vec, &e->gun);
            njPopMatrixEx();
            if (U8(e->fx) != 0) {
                Float scale[2];

                scale[0] = st_enemy_scale[0];
                scale[1] = st_enemy_scale[1];
                follow_create(0, ((U8(e->ev[2]) & 1) == 0 ? 4 : 7) << 16 | 0x1800000, e, (Float *)&e->pt, scale, e->ay);
                e->fx = 0;
            }
        } else {
            task_end(e);
        }
    }
}

/* 8C0D4528: an enemy's draw: its model at its place (z less the camera's distance), turned about x, y and z by its
   angles; its model drawn with its motion (the result kept as done), and the model's other side when its flag bit 1
   is set; an enemy not done is in the hit list */
void st_enemy_draw(void *work)
{
    Enemy *e = work;
    Uint32 flags = 0;

    njPushMatrixEx();
    njTranslate(0, e->pos.x, e->pos.y, e->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, e->ax + 0x4000);
    njRotateY(0, e->ay);
    njRotateZ(0, e->az);
    e->done = obj_model_draw_motion(e->frame, 0x08000001, 0x40000, (DrawObj *)e->ev, U8(e->motion));
    if ((U8(e->ev[2]) & 2) != 0) {
        flags = 0x10000;
    }
    model_draw(flags, 0x40001);
    if (U8(e->done) == 0) {
        hit_list_add(3, (HitObj *)e->ev);
    }
    njPopMatrixEx();
}

/* 8C0D4908: makes an enemy from a stage record (the same as enemy_create, stage_enemy.c): its task (st_enemy_update,
   st_enemy_draw, list 3, work 0x94 + extra), its stage event set up from the record by the two tables, its state 0, no
   fx, motion 0 with flags 1, frame 0, scale 1, its extra data after the work; 0 when there is no task */
Enemy *st_enemy_create(EnemyRec *rec, Uint32 extra)
{
    Enemy *e;

    e = task_create(st_enemy_update, st_enemy_draw, extra + 0x94, 3);
    if (e != 0) {
        part_make((Uint8 *)e, (Sint32 *)rec, 10, (Sint32)st_enemy_tab_a, (Sint32)st_enemy_tab_b);
        e->state = 0;
        e->fx = 0;
        e->motion = 0;
        e->mflags = 1;
        e->frame = 0.0f;
        e->scale = 1.0f;
        e->extra = (EnemyExtra *)e->extra_data;
    }
    return e;
}

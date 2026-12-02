/* enemy.c: stage 1's enemies. enemy_spawn makes one from a stage record (task enemy_update, enemy_draw, list 3,
   work 0x94 with 0x20 bytes of extra data); its update runs its kind's update (the table by the record's kind);
   when its stage event has started it is killed (sparks, a sound) instead. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "obj_draw.h"
#include "bullet.h"
#include "bolt.h"
#include "collide.h"
#include "follow_fx.h"
#include "motion.h"
#include "sound.h"
#include "spray.h"
#include "stage_bar.h"
#include "ikmath.h"
#include "stage_enemy.h"
#include "game.h"
#include "aim.h"
#include "body.h"
#include "wisp.h"
#include "part.h"

extern Float rand_f(void);                             /* 8C07954C */
extern Uint32 rand16(void);                            /* 8C079530 */
extern Uint8 DAT_8c0e1498[];                          /* 8C0E1498: the set-up's first table */
extern Uint8 DAT_8c0e14a0[];                          /* 8C0E14A0: the set-up's second table */
extern Sint32 (*PTR_8c0e14b4[])(void *);              /* 8C0E14B4: the kinds' updates */
extern void (*PTR_8c0e14a8[])(void *);                /* 8C0E14A8: the kinds' inits */
extern Uint8 DAT_8c174e18;                            /* 8C174E18: the stage's count of ships */

/* 8C094F84: an enemy's update: its stage event (stage_bar_set); when it has started, the enemy is killed (its
   sparks, two bullets when its motion is 1, a sound); else its kind's update runs and, while it lives, its motion
   steps, its gun and its draw place are worked out, and a bolt it fired makes a follow */
void enemy_update(void *work)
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
            Float vec[3] = {0.0f, 2.3f, 0.0f};
            motion_step(U8(e->mflags), 0x30000, U8(e->motion), &e->frame, e->scale);
            njPushMatrixEx();
            njTranslate(0, e->pos.x, e->pos.y, 0.0f);
            njRotateZ(0, e->ay);
            njCalcPointEx((NJS_POINT3 *)vec, &e->pt);
            njTranslate(0, rand_f(), 0.0f, 0.0f);
            njCalcPointEx((NJS_POINT3 *)vec, &e->gun);
            njPopMatrixEx();
            if (U8(e->fx) != 0) {
                Float scale[2];
                scale[0] = 0.75f;
                scale[1] = 0.75f;
                follow_create(0, ((U8(e->ev[2]) & 1) == 0 ? 4 : 7) << 16 | 0x1800000, e, (Float *)&e->pt, scale, e->ay);
                e->fx = 0;
            }
        } else {
            task_end(e);
        }
    }
}


/* 8C094C5C: a pod's step (w its work, x its extra): kind 1 turns to 2 when its speed's side changes (its speed
   a quarter); both fall by 0.0015 more each frame; phase 0 waits 20 frames, phase 1 speeds up in x and ends when
   its draw is done; it moves, aims a shot at the ship at its frame, turns by its x speed. 1: ended */
Sint32 pod_step(Pod *w, PodExtra *x)
{
    Sint32 id;
    Uint8 side;

    if (x->kind == 1) {
        side = 0.0f < w->vel.x;
        if (side == x->side) {
            x->side = side;
        } else {
            x->speed = x->speed * 0.25f;
            x->kind = 2;
        }
        w->vel.y = w->vel.y + 0.0015f;
    } else if (x->kind == 2) {
        w->vel.y = w->vel.y + 0.0015f;
    }
    if (x->phase == 0) {
        if (x->count > 20) {
            x->phase = x->phase + 1;
        }
    } else if (x->phase == 1) {
        w->vel.x = w->vel.x + x->speed;
        if (U8(w->done) != 0) {
            return 1;
        }
    }
    part_move((Float *)w);
    if (x->fire != 0 && x->count == x->fire_at) {
        if ((U8(w->ev[2]) & 1) == 0) {
            id = 0x22;
        } else {
            id = 0x11;
        }
        wisp_aim_a(0.4f, id, &w->pos, aim_angle(2, (Float *)&w->pos));
    }
    w->az = (Sint32)(w->vel.x * 4096.0f);
    x->count = x->count + 1;
    return 0;
}

/* 8C094D7C: a pod's step (the first maker's task), then it turns to face its drift: y = 0x8000 - x speed * 4096 */
Sint32 pod_update_a(Pod *w)
{
    Sint32 r = pod_step(w, w->extra);

    if (r != 0) {
        return 1;
    }
    w->ay = (Sint32)(-w->vel.x * 4096.0f + 32768.0f);
    return 0;
}

/* 8C094DC4: a pod's step (the second maker's task): pod_step alone */
Sint32 pod_update_b(Pod *w)
{
    return pod_step(w, w->extra);
}

/* 8C094DD4: makes a pod from a stage record (part_a_make when its tail's count is 0, else part_b_make): its
   step, its speed (the record's), and its extra data: phase 0, frame 0, the record's kind, its x speed's side, its
   fire (tail step) and when (tail delay), its x speed (the record's +0x24) */
Pod *pod_spawn(EnemyRec *rec)
{
    Pod *w;
    PodExtra *x;

    if (rec->tail.count == 0) {
        w = (Pod *)part_a_make((Sint32 *)rec, 12);
        if (w != 0) {
            w->step = pod_update_a;
            x = w->extra;
        }
    } else {
        w = (Pod *)part_b_make((Sint32 *)rec, 12);
        if (w != 0) {
            w->step = pod_update_b;
            x = w->extra;
        }
    }
    if (w != 0) {
        w->vel.x = rec->path.vel.x;
        w->vel.y = rec->path.vel.y;
        w->vel.z = rec->path.vel.z;
        x->phase = 0;
        x->count = 0;
        x->speed = rec->path.amp;
        x->kind = rec->tail.kind;
        x->side = 0.0f < w->vel.x;
        x->fire = rec->tail.step;
        if (x->fire != 0) {
            x->fire_at = rec->tail.delay;
        }
    }
    return w;
}

/* 8C094EA4: an enemy's draw: its model at its place (z less the camera's distance), turned about x, y and z by its
   angles; its model drawn with its motion (the result kept as done), and the model's other side when its flag
   bit 1 is set; an enemy not done is in the hit list */
void enemy_draw(void *work)
{
    Enemy *e = work;
    Uint32 flags = 0;

    njPushMatrixEx();
    njTranslate(0, e->pos.x, e->pos.y, e->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, e->ax + 0x4000);
    njRotateY(0, e->ay);
    njRotateZ(0, e->az);
    e->done = obj_model_draw_motion(e->frame, 0x08000001, 0x30000, (DrawObj *)e->ev, U8(e->motion));
    if ((U8(e->ev[2]) & 2) != 0) {
        flags = 0x10000;
    }
    model_draw(flags, 0x30001);
    if (U8(e->done) == 0) {
        hit_list_add(3, (HitObj *)e->ev);
    }
    njPopMatrixEx();
}

/* 8C095284: makes an enemy (task enemy_update, enemy_draw, list 3, work 0x94 + extra) with its stage event set up
   from the stage record by the two tables, its state, its motion and its extra data pointer set */
Enemy *enemy_create(EnemyRec *rec, Uint32 extra)
{
    Enemy *e;

    e = task_create(enemy_update, enemy_draw, extra + 0x94, 3);
    if (e != 0) {
        part_make((Uint8 *)e, (Sint32 *)rec, 10, (Sint32)DAT_8c0e1498, (Sint32)DAT_8c0e14a0);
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

/* 8C095764: kind 0's update: it ends when it is below the ground (y under 0) and its draw is done; else it speeds
   up in x by its speed, falls less (to -0.375), turns by its x speed and, while the stage has two ships or the
   record's flag 6 is set, fires a bolt at the frames 16 to 32 every fourth; it moves */
Sint32 enemy_kind0(void *work)
{
    Enemy *e = work;
    EnemyExtra *x = e->extra;
    Sint32 id;

    if (0.0f > e->pos.y && U8(e->done) != 0) {
        return 1;
    }
    e->vel.x = e->vel.x + x->speed;
    if (e->vel.y < -0.375f) {
        e->vel.y = e->vel.y + 0.0125f;
    }
    e->az = (Sint32)(e->vel.x * 2048.0f);
    if ((DAT_8c174e18 >= 2 || x->tail->flag6 != 0) && x->count >= 16 && x->count <= 32 && (x->count & 3) == 0) {
        if ((U8(e->ev[2]) & 1) == 0) {
            id = 0x22;
        } else {
            id = 0x11;
        }
        bolt_aim_b(-e->vel.y + (rand_f() * 0.125f + 0.375f), id, &e->gun, e->ay);
        e->fx = 1;
    }
    part_move((Float *)e);
    x->count = x->count + 1;
    return 0;
}

/* 8C095870: kind 0's init: motion flags 0; its x speed the record's amplitude; its motion 1 when that is above 0
   else 2; its scale 0.5 */
void enemy_kind0_init(void *work)
{
    Enemy *e = work;
    EnemyExtra *x = e->extra;

    e->mflags = 0;
    x->speed = x->path->amp;
    e->motion = x->speed > 0.0f ? 1 : 2;
    e->scale = 0.5f;
}

/* 8C0958A8: kind 1's update, by its state: 0 slows (x 0.95) for 17 frames; 1 turns toward the ship, fires a bolt
   every fourth frame between 64 and its length less 16 (motion 1 or 2 by the side, its frame 0), stops the motion
   at the length less 16 and goes on at the length; 2 turns and waits 60 frames, then resets its motion by the
   side; 3 speeds out sideways and up until its draw is done (it ends). Then it turns by its x speed and moves;
   until its first motion has ended it sets motion 0 with flags 1 */
Sint32 enemy_kind1(void *work)
{
    Enemy *e = work;
    EnemyExtra *x = e->extra;
    Sint32 id;
    Uint16 n;

    if (e->state == 0) {
        e->vel.x = e->vel.x * 0.95f;
        e->vel.y = e->vel.y * 0.95f;
        n = x->count;
        x->count = n + 1;
        if (n > 16) {
            x->count = 0;
            e->state = e->state + 1;
        }
    } else if (e->state == 1) {
        e->ay = aim_turn_to(2, (Float *)&e->pos, e->ay, 0x80);
        n = x->count;
        if (n > 64 && n < x->tail->count * 16 - 16 && (n & 3) == 0) {
            if ((U8(e->ev[2]) & 1) == 0) {
                id = 0x22;
            } else {
                id = 0x11;
            }
            bolt_aim_b(rand_f() * 0.075f + 0.575f, id, &e->gun, e->ay);
            if (e->pos.x > 0.0f) {
                e->motion = 1;
            } else {
                e->motion = 2;
            }
            e->frame = 0.0f;
            e->fx = 1;
        }
        if (x->count == x->tail->count * 16 - 16) {
            e->motion = 0;
            e->frame = 0.0f;
        }
        n = x->count;
        x->count = n + 1;
        if (n > x->tail->count * 16) {
            x->count = 0;
            e->state = e->state + 1;
        }
        e->vel.x = e->vel.x * 0.95f;
        e->vel.y = e->vel.y * 0.95f;
    } else if (e->state == 2) {
        e->ay = aim_turn_to(2, (Float *)&e->pos, e->ay, 0x80);
        n = x->count;
        x->count = n + 1;
        if (n > 60) {
            e->frame = 0.0f;
            e->mflags = 0;
            if (e->pos.x > 0.0f) {
                e->motion = 1;
            } else {
                e->motion = 2;
            }
            e->state = e->state + 1;
        }
    } else if (e->state == 3) {
        if (e->pos.x > 0.0f) {
            e->vel.x = e->vel.x + 0.015f;
        } else {
            e->vel.x = e->vel.x - 0.015f;
        }
        e->vel.y = e->vel.y + 0.015f;
        if (U8(e->done) != 0) {
            return 1;
        }
    }
    e->az = (Sint32)(e->vel.x * 8192.0f);
    part_move((Float *)e);
    if (x->done == 0 && e->frame == 0.0f) {
        e->motion = 0;
        e->mflags = 1;
        x->done = 1;
    }
    return 0;
}

/* 8C095B10: kind 1's init: its motion 1 or 2 by the side, its frame the last of motion 1 of the model 0x30000,
   motion flags 2, its first motion not ended */
void enemy_kind1_init(void *work)
{
    Enemy *e = work;
    EnemyExtra *x = e->extra;

    e->motion = e->pos.x > 0.0f ? 1 : 2;
    e->frame = motion_last(0x30000, 1);
    e->mflags = 2;
    x->done = 0;
}

/* 8C095B5C: kind 2's update: it ends when below the ground and drawn; it rises slowly (to -0.1); its phase steps by
   its record's step * 16; x = amp * sin(phase) + off; y by its speed; it turns by cos(phase) (the amplitude's
   sign); while the phase is in its fire span (by the side) it fires a bolt every fourth frame; its motion 1 or 2
   by the phase and the amplitude's sign, its frame |cos| of the motion's last; z shrinks; it moves */
Sint32 enemy_kind2(void *work)
{
    Enemy *e = work;
    EnemyExtra *x = e->extra;
    EnemyPath *path;
    Sint32 ok;
    Sint32 a;
    Float c;
    Float v[3];
    Sint32 id;

    if (0.0f > e->pos.y && U8(e->done) != 0) {
        return 1;
    }
    if (e->vel.y < -0.1f) {
        e->vel.y = e->vel.y + 0.001f;
    }
    x->phase = x->phase + x->tail->step * 16;
    path = x->path;
    e->pos.x = path->amp * njSin(x->phase) + path->off;
    e->pos.y = e->pos.y + e->vel.y;
    if (x->path->amp > 0.0f) {
        e->az = (Sint32)(njCos(x->phase) * 2048.0f);
    } else {
        e->az = (Sint32)(-njCos(x->phase) * 2048.0f);
    }
    a = x->phase & 0x7FFF;
    ok = 0;
    if (x->tail->flag7 == 0) {
        if (a <= 0x2800 || a >= 0x5800) {
            ok = 1;
        }
    } else {
        if (a > 0x3000 && a < 0x5000) {
            ok = 1;
        }
    }
    if (ok && (x->count & 3) == 0) {
        v[0] = e->vel.x;
        v[1] = rand_f() * 0.125f + -1.25f;
        v[2] = 0.0f;
        if ((U8(e->ev[2]) & 1) == 0) {
            id = 0x22;
        } else {
            id = 0x11;
        }
        bolt_fire(id, &e->gun, v, e->ay);
        e->fx = 1;
    }
    a = x->phase & 0xFFFF;
    if (x->path->amp > 0.0f) {
        ok = 1;
        if (!(0x4000 > a) && !(a > 0xC000)) {
            ok = 0;
        }
        if (ok) {
            e->motion = 1;
        } else {
            e->motion = 2;
        }
    } else {
        ok = 1;
        if (!(0x4000 > a) && !(a > 0xC000)) {
            ok = 0;
        }
        if (ok) {
            e->motion = 2;
        } else {
            e->motion = 1;
        }
    }
    c = njCos(x->phase);
    if (0.0f > c) {
        c = -c;
    }
    e->frame = c * motion_last(0x30000, e->motion);
    e->pos.z = e->pos.z * 0.975f;
    x->count = x->count + 1;
    part_move((Float *)e);
    return 0;
}

/* 8C095D88: kind 2's init: motion flags 0, frame 0, its phase the record's count * 256; its motion 1 or 2 by the
   phase (the half turn from 0x4000 to 0xC000 against the rest) and the amplitude's sign; scale 0 */
void enemy_kind2_init(void *work)
{
    Enemy *e = work;
    EnemyExtra *x = e->extra;
    Sint32 ok;
    Sint32 a;

    e->mflags = 0;
    x->count = 0;
    x->phase = x->tail->count << 8;
    a = x->phase & 0xFFFF;
    if (x->path->amp > 0.0f) {
        ok = 1;
        if (!(0x4000 > a) && !(a > 0xC000)) {
            ok = 0;
        }
        if (ok) {
            e->motion = 1;
        } else {
            e->motion = 2;
        }
    } else {
        ok = 1;
        if (!(0x4000 > a) && !(a > 0xC000)) {
            ok = 0;
        }
        if (ok) {
            e->motion = 2;
        } else {
            e->motion = 1;
        }
    }
    e->scale = 0.0f;
}

/* 8C095E04: makes an enemy from a stage record (enemy_create with 0x20 bytes of extra data): its kind's update
   (table 8C0E14B4 by the tail's kind), its speed (the record's), its extra data (frame 0, the record's end and
   path) and its kind's init (table 8C0E14A8) */
Enemy *enemy_spawn(EnemyRec *rec)
{
    Enemy *e;
    EnemyExtra *x;

    e = enemy_create(rec, 0x20);
    if (e != 0) {
        e->kind_update = PTR_8c0e14b4[rec->tail.kind];
        x = e->extra;
        e->vel.x = rec->path.vel.x;
        e->vel.y = rec->path.vel.y;
        e->vel.z = rec->path.vel.z;
        x->count = 0;
        x->tail = &rec->tail;
        x->path = &rec->path;
        PTR_8c0e14a8[x->tail->kind](e);
    }
    return e;
}

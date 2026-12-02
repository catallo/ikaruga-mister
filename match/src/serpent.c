/* serpent.c: stage 1's serpents: the group task (serpent_group_create, list 4) moves two places along the boss path
   from stage place 7500 back (they wrap at 1) and has two serpents. A serpent (serpent_create: task serpent_update,
   draw 8C098318, work 0xE4, list 4) is made of 8 or 12 segments (FUN_8c097f84) and a hit object; it flies in
   from off the field, swings to its place on the path, follows the path (its angle turned by its sideways speed)
   until it is hit; when its hit points are gone it bursts into bullets, takes one off the group's count and
   (while the group's travel is below 0.725) makes the timer for the next one (boss_pose_timer_make). */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "game.h"
#include "script.h"
#include "object.h"
#include "motion.h"
#include "sound.h"
#include "bullet.h"
#include "spray.h"
#include "boss_move.h"
#include "serpent.h"

extern Float rand_f(void);                          /* 8C07954C: -1 to 1 */
extern Sint32 rand16(void);                         /* 8C079530 */
extern void stage_bar_set(void *ev);                /* 8C08FF98: the boss bar from a hit object */
extern void FUN_8c097f84(Serpent *s, Sint32 zero, SerpentRow *row, Uint32 w, void (*fn)(void *));  /* 8C097F84: a segment */
extern void FUN_8c098030(void *work);               /* 8C098030: a first segment's routine (not named) */
extern void FUN_8c0980e4(void *work);               /* 8C0980E4: a second segment's routine (not named) */
extern void FUN_8c098318(void *work);               /* 8C098318: a serpent's draw (not named) */
extern HitPart DAT_8c0e1878[];                      /* 8C0E1878: a serpent's hit parts */
extern HitPart DAT_8c0e1920[];                      /* 8C0E1920 */
extern SerpentRow DAT_8c0e16c8[12];                 /* 8C0E16C8: the second form's segments */
extern SerpentRow DAT_8c0e1788[8];                  /* 8C0E1788: the first form's segments */

/* 8C098510: a serpent's update. Without hit points it bursts: its hit object's kill (kill_fx_b), 4 bullets
   from random places about it, and the group's count goes down (and a timer for the next, when the group has not
   travelled far), then it ends. Else by its state: 0 starts the swing (from where it is to its path's place or
   20 up), 1 and 2 swing (the first form toward its path, the second held), 3 follows the path and turns, 4 flies
   on its way until it is hit; its motion goes on and its sound is played once */
void serpent_update(void *work)
{
    Serpent *s = work;
    NJS_POINT3 pos;
    NJS_POINT3 v3;
    NJS_POINT3 b;
    Uint8 i;
    Float f, g;

    stage_bar_set(&s->hit_obj);
    if (s->hit_obj.hp == 0) {
        pos.x = s->pos[0];
        pos.y = s->pos[1];
        pos.z = 0.0f;
        kill_fx_b(0, (Uint8 *)&s->hit_obj, &pos, (NJS_POINT3 *)s->vel, 1.0f, 50);
        njPushMatrixEx();
        njTranslateEx((NJS_POINT3 *)s->pos);
        njRotateY(0, s->ang[1]);
        njTranslate(0, 0.0f, -10.0f, 0.0f);
        for (i = 0; i < 4; i++) {
            njPushMatrixEx();
            njTranslate(0, rand_f() * 2.25f, 0.0f, 0.0f);
            njGetTranslation(0, &v3);
            njPopMatrixEx();
            b.x = rand_f() * 0.25f + s->vel[0];
            b.y = (rand_f() * 0.125f + s->vel[1]) - 0.075f;
            b.z = s->vel[2];
            bullet_create(2, &v3, &b, rand16(), (rand16() & 0x1FF) - 0x100, 0.0f, 0.95f, 2.5f);
            njTranslate(0, 0.0f, -6.25f, 0.0f);
        }
        njPopMatrixEx();
        if (s->mode == 0 && s->group->travel < 0.725f) {
            boss_pose_timer_make((BossMove *)s->group, (Sint8)s->kind, 0.225f > s->group->travel ? 0.225f : 0.725f);
        }
        s->group->count--;
        task_end(s);
        snd_shot_play(&pos, 0x10B);
    } else {
        switch (s->state) {
        case 0:
            snd_shot_play((NJS_POINT3 *)s->pos, 0x101);
            s->timer = 0x4000;
            s->state++;
            s->from[0] = s->pos[0];
            s->from[1] = s->pos[1];
            s->from[2] = s->pos[2];
            if (s->mode == 0) {
                boss_path_point(s->group->t[s->kind], s->to);
                s->to[1] = 20.0f;
            }
            /* fall through */
        case 1:
            if (s->mode == 0) {
                boss_pose_init((BossMove *)s);
            } else {
                boss_path_point(s->group->t[s->kind], s->to);
            }
            s->timer += 0x60;
            if (s->timer < 0x8000) {
                f = (njCos(s->timer) + 1.0f) * 0.5f;
                g = 1.0f - f;
                s->pos[0] = f * s->from[0] + g * s->to[0];
                s->pos[1] = f * s->from[1] + g * s->to[1];
                if (s->mode != 0) {
                    s->pos[2] = f * s->from[2] + g * s->to[2];
                }
            } else {
                s->arrived = 1;
                if (s->mode == 0) {
                    s->pos[1] = s->to[1];
                    s->from[0] = s->pos[0];
                    s->from[1] = s->pos[1];
                    s->from[2] = s->pos[2];
                    boss_path_point(s->group->t[s->kind], s->to);
                } else {
                    boss_path_point(s->group->t[s->kind], s->pos);
                }
                s->timer = 0;
                s->state++;
            }
            break;
        case 2:
            if (s->mode == 0) {
                boss_pose_init((BossMove *)s);
                s->timer += 0x100;
                if (s->timer < 0x8000) {
                    f = (njCos(s->timer) + 1.0f) * 0.5f;
                    g = 1.0f - f;
                    s->pos[1] = f * s->from[1] + g * s->to[1];
                } else {
                    s->pos[0] = s->to[0];
                    s->pos[1] = s->to[1];
                    s->pos[2] = s->to[2];
                    s->ang[0] = 0;
                    s->ang[1] = 0;
                    s->ang[2] = 0;
                    s->state++;
                }
            } else {
                boss_path_point(s->group->t[s->kind], s->pos);
                s->timer++;
                if (s->timer > 0x78) {
                    s->state++;
                }
            }
            break;
        case 3:
            if (s->group->travel > 1.45f) {
                s->state++;
            }
            s->vel[0] = s->pos[0];
            s->vel[1] = s->pos[1];
            s->vel[2] = s->pos[2];
            boss_path_point(s->group->t[s->kind], s->pos);
            s->vel[0] = s->pos[0] - s->vel[0];
            s->vel[1] = s->pos[1] - s->vel[1];
            s->vel[2] = s->pos[2] - s->vel[2];
            s->ang[1] = (Sint32)(s->vel[0] * -2048.0f * 0.05f + (Float)s->ang[1] * 0.95f);
            break;
        case 4:
            if (s->hit != 0) {
                s->group->count--;
                task_end(s);
                return;
            }
            s->pos[1] = s->pos[1] + s->vel[1];
            break;
        }
        motion_step(1, 0x20000, 0, &s->frame, 1.0f);
        if (s->sound != 0) {
            snd_shot_play((NJS_POINT3 *)s->pos, 0x102);
            s->sound = 0;
        }
    }
}

/* 8C098B38: a serpent's end: its nodes closed (not a routine in Ghidra's list) */
void serpent_end(void *work)
{
    Serpent *s = work;

    model_nodes_close(s->nodes);
}

/* 8C098B48: makes a serpent for a group (task serpent_update, draw 8C098318, work 0xE4, list 4) on one of its two
   paths (kind) in a form (mode 0: 8 segments, from off the field at the side (x 2 or 1.25 times the path's),
   y -250; else 12, from y 250 and z 40): its hit object (team 0x35 for the first path, 0x36 for the second, 120 hit
   points), its segments and its model's nodes (hooks boss_swing_move, boss_swing_rot). It returns nothing, but
   its caller keeps r0 (0 with no memory, else the last register: 0x68) in the group */
Serpent *serpent_create(SerpentGroup *g, Sint8 kind, Sint8 mode)
{
    Serpent *s;
    Uint8 i;

    s = task_create(serpent_update, FUN_8c098318, 0xE4, 4);
    if (s != 0) {
        ((Task *)s)[-1].end = serpent_end;
        s->sound = 0;
        s->group = g;
        s->kind = kind;
        s->mode = mode;
        boss_path_point(s->group->t[s->kind], s->pos);
        if ((Uint8)mode == 0) {
            if ((Uint8)kind != 0) {
                s->pos[0] = s->pos[0] * 1.25f;
            } else {
                s->pos[0] = s->pos[0] * 2.0f;
            }
            s->pos[1] = -250.0f;
        } else {
            s->pos[1] = 250.0f;
            s->pos[2] = 40.0f;
        }
        s->vel[0] = 0.0f;
        s->vel[1] = 0.0f;
        s->vel[2] = 0.0f;
        s->ang[0] = 0;
        s->ang[1] = 0;
        s->ang[2] = 0;
        s->frame = 0.0f;
        s->state = 0;
        s->arrived = 0;
        s->phase = 0;
        obj_make(s, &s->hit_obj, (Uint8)kind == 0 ? 0x35 : 0x36, 120, 1, DAT_8c0e1878, DAT_8c0e1920);
        if (s->mode == 0) {
            for (i = 0; i < 8; i++) {
                FUN_8c097f84(s, 0, &DAT_8c0e1788[i], DAT_8c0e1788[i].w, i < 4 ? FUN_8c098030 : FUN_8c0980e4);
            }
            s->count = 8;
        } else {
            for (i = 0; i < 12; i++) {
                FUN_8c097f84(s, 0, &DAT_8c0e16c8[i], DAT_8c0e16c8[i].w, i < 6 ? FUN_8c098030 : FUN_8c0980e4);
            }
            s->count = 12;
        }
        s->nodes = model_nodes_open(0x20000);
        s->nodes[4].before = (void (*)(void *))boss_swing_move;
        s->nodes[5].before = (void (*)(void *))boss_swing_rot;
    }
    /* no return: the game leaves r0 as it is (the group keeps whatever that is) */
}

/* 8C098D40: the group's update: ends past stage place 7500 or with no count left; waits 302 frames, then the two
   paths' places go on by its speed (up by 1.25e-5 to 0.00125) and wrap at 1; the travel goes on too */
void serpent_group_update(void *work)
{
    SerpentGroup *g = work;
    Uint16 t;

    if (stage_state_q.pos > 7500.0f) {
        task_end(g);
    } else if (g->count == 0) {
        task_end(g);
    } else {
        switch (g->state) {
        case 0:
            t = g->timer;
            g->timer = t + 1;
            if (t > 300) {
                g->state++;
            }
            break;
        case 1:
            if (g->speed < 0.00125f) {
                g->speed = g->speed + 1.25e-05f;
            }
            g->travel = g->travel + g->speed;
            g->t[0] = g->t[0] + g->speed;
            if (g->t[0] > 1.0f) {
                g->t[0] = g->t[0] - 1.0f;
            }
            g->t[1] = g->t[1] + g->speed;
            if (g->t[1] > 1.0f) {
                g->t[1] = g->t[1] - 1.0f;
            }
            break;
        }
    }
}

/* 8C098E0C: makes the group (task serpent_group_update, no draw, list 4, work 0x1C): paths at 0 and 0.5, its two
   serpents (first form on each path), a count of 4 */
SerpentGroup *serpent_group_create(void)
{
    SerpentGroup *g;

    g = task_create(serpent_group_update, 0, 0x1C, 4);
    if (g != 0) {
        g->state = 0;
        g->timer = 0;
        g->t[0] = 0.0f;
        g->t[1] = 0.5f;
        g->travel = 0.0f;
        g->speed = 0.0f;
        g->serpent[0] = serpent_create(g, 0, 0);
        g->serpent[1] = serpent_create(g, 1, 0);
        g->count = 4;
    }
    return g;
}

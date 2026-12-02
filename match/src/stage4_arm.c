/* stage4_arm.c: a stage 4 part's arm, the bar that grows out of a part (stage4_part_update makes one, 8C0BCEF8): a task on
   list 3 with stage4_arm_update and stage4_arm_draw, its node tree (model 0x20007) with the start hook stage4_arm_init, its
   end closing the tree (stage4_arm_end), and its hit object (team 0x35 or 0x36 by side, hp 8). It grows out of the part along
   x by 0.1 a frame (flag 0) or shrinks from 54 (flag set); the part's +0x44 (grows) or +0x48 (shrinks) follows it. While its
   length is between 5 and 49 it turns toward the ship (aim_turn_to), fires a wisp and a piece each time its timer runs out,
   and is hit. When its hit points are out it bursts and ends. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "model.h"
#include "obj_draw.h"
#include "object.h"
#include "ikmath.h"
#include "aim.h"
#include "wisp.h"
#include "piece_fx.h"
#include "spray.h"
#include "kill_burst.h"
#include "sound.h"
#include "stage_bar.h"
#include "stage4_arm.h"

extern NJS_POINT3 DAT_8c0f6a8c;             /* 8C0F6A8C: the arm's start point (its aim point, by point_to_field) */
extern NJS_POINT3 DAT_8c0f6a98;             /* 8C0F6A98: the point its place is taken from in the draw */
extern Sint16 DAT_8c0f6aa4[];               /* 8C0F6AA4: the shot timers by the part's byte +0x28 (a table of 8 shorts) */
extern HitPart DAT_8c0f6ab0;                /* 8C0F6AB0: the arm's first parts */
extern HitPart DAT_8c0f6ab8;                /* 8C0F6AB8: its second parts */
extern void stage4_arm_end(void *work);       /* 8C0BCEEC: the task's end: model_nodes_close of the work's node tree */

/* 8C0BCB78: an arm's burst: its velocity's x turned about, a burst of sparks at its place (kill_burst, speed 1.5, 0xC2,
   mask 0xFFFF) and a sound (0x10B) */
void stage4_arm_burst(void *work)
{
    Stage4Arm *g = work;

    g->vel.x = -g->vel.x;
    kill_burst(1.5f, 0xC2, &g->pos, &g->vel, 0xFFFF);
    snd_shot_play(&g->pos, 0x10B);
}

/* 8C0BCBC8: an arm's start values (its node tree's hook): its turn about Y (its angle plus 0x8000), its aim point from
   8C0F6A8C by point_to_field, and its z zero */
void stage4_arm_init(void *work)
{
    Stage4Arm *g = work;
    NJS_POINT3 a = DAT_8c0f6a8c;

    njRotateY(0, g->angle + 0x8000);
    point_to_field(&a, (NJS_POINT2 *)&g->aim);
    g->aim.z = 0.0f;
}

/* 8C0BCC18: an arm's draw: when it has reached its part's limit (the part's +0x48 less 3 for flag 0, else its +0x44
   plus 3), it bursts and ends. Else its model (0x20007) is drawn in the part's matrix (+0x2B4), at its length along x; its
   place is taken from 8C0F6A98 (z zero), and it is added to the hit list (3) while it is active */
void stage4_arm_draw(void *work)
{
    Stage4Arm *g = work;
    Stage4Part *part = g->part;
    NJS_POINT3 a;

    if (g->flag == 0) {
        if (*(Float *)((Uint8 *)part + 0x48) - 3.0f < g->len) {
            stage4_arm_burst(g);
            task_end(g);
            return;
        }
    } else if (g->len < *(Float *)((Uint8 *)part + 0x44) + 3.0f) {
        stage4_arm_burst(g);
        task_end(g);
        return;
    }
    njPushMatrixEx();
    njSetMatrix(0, (Float (*)[16])((Uint8 *)part + 0x2B4));
    njTranslate(0, g->len, 0.0f, 0.0f);
    g->drawn = (Uint8)obj_model_draw_nodes(0x48000001, 0x20007, (DrawObj *)&g->hit, g->nodes, g);
    a = DAT_8c0f6a98;
    point_to_field(&a, (NJS_POINT2 *)&g->pos);
    g->pos.z = 0.0f;
    if (g->active != 0) {
        hit_list_add(3, &g->hit);
    }
    njPopMatrixEx();
}

/* 8C0BCD44: an arm's update: a stage event for its hit object first. If its hit points are out, it bursts (kill_fx, speed
   1.5, 0xC2, five pieces; a sound 6) and ends. Else its length goes on by 0.1 (or -0.1 for flag set), the part's limit
   follows it (+0x44 raised for flag 0, +0x48 lowered otherwise), and it is active while its length is between 5 and 49. Then,
   while between 5 and 49, it turns toward the ship (aim_turn_to, 0xA0 a frame); when its timer runs out, a wisp (wisp_aim_a,
   0.625, kind 17 or 34 by its team) and a piece (piece_spawn, 0.25, 20; 7 or 4) are made from its aim point, and its timer is
   reloaded from the table by the part's byte +0x28; else the timer counts down */
void stage4_arm_update(void *work)
{
    Stage4Arm *g = work;
    Stage4Part *part = g->part;
    Float step;

    stage_bar_set(&g->hit);
    if (g->hit.hp == 0) {
        kill_fx(0xC2, (Uint8 *)&g->hit, &g->pos, (Uint32)&g->vel, 1.5f, 5);
        snd_shot_play(&g->pos, 6);
        task_end(g);
        return;
    }
    if (g->flag == 0) {
        step = 0.1f;
    } else {
        step = -0.1f;
    }
    g->len = g->len + step;
    if (g->flag == 0) {
        if (*(Float *)((Uint8 *)part + 0x44) < g->len) {
            *(Float *)((Uint8 *)part + 0x44) = g->len;
        }
    } else {
        if (g->len < *(Float *)((Uint8 *)part + 0x48)) {
            *(Float *)((Uint8 *)part + 0x48) = g->len;
        }
    }
    if (g->len <= 5.0f || 49.0f <= g->len) {
        g->active = 0;
    } else {
        g->active = 1;
    }
    if (5.0f < g->len && g->len < 49.0f) {
        g->angle = aim_turn_to(2, (Float *)&g->aim, g->angle, 0xA0);
        if (g->timer == 0) {
            wisp_aim_a(0.625f, (g->hit.team & 1) ? 17 : 34, &g->aim, g->angle);
            piece_spawn((g->hit.team & 1) ? 7 : 4, g, &g->aim, 0.25f, 20.0f);
            g->timer = DAT_8c0f6aa4[*((Uint8 *)part + 0x28)];
        } else {
            g->timer = g->timer - 1;
        }
    }
}

/* 8C0BCEF8: makes an arm for a part (side 0 or 1: team 0x35 or 0x36; flag 0 or nonzero, which way it grows): task
   stage4_arm_update and stage4_arm_draw (0x88 bytes, list 3); its node tree (model 0x20007) with the start hook; its end; its
   flag and its length (0, or 54 for flag set); its part; its hit object (obj_make, hp 8, power 1); its velocity x (-0.1, or 0.1
   for flag set); its angle 0x8000; its timer 0 */
void stage4_arm_make(Stage4Part *part, Uint8 side, Uint8 flag)
{
    Stage4Arm *g = task_create(stage4_arm_update, stage4_arm_draw, 0x88, 3);

    if (g != 0) {
        g->nodes = model_nodes_open(0x20007);
        *(void (**)(void *))((Uint8 *)g->nodes + 0x18) = stage4_arm_init;
        ((Task *)g - 1)->end = stage4_arm_end;
        g->flag = flag;
        g->unk_70 = 0;
        g->active = 0;
        if (flag != 0) {
            g->len = 54.0f;
        } else {
            g->len = 0.0f;
        }
        g->part = part;
        g->drawn = 0;
        if (side == 0) {
            obj_make(g, &g->hit, 0x35, 8, 1, &DAT_8c0f6ab0, &DAT_8c0f6ab8);
        } else {
            obj_make(g, &g->hit, 0x36, 8, 1, &DAT_8c0f6ab0, &DAT_8c0f6ab8);
        }
        if (g->flag == 0) {
            g->vel.x = -0.1f;
        } else {
            g->vel.x = 0.1f;
        }
        g->vel.y = 0.0f;
        g->vel.z = 0.0f;
        g->unk_1c = 0;
        g->angle = 0x8000;
        g->unk_24 = 0;
        g->timer = 0;
    }
}

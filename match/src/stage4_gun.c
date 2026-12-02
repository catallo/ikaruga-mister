/* stage4_gun.c: stage 4's guns, the first kind of piece on a part's two sides (stage4_part_init makes them): each is
   a task on list 3 with its hit object (team 0x35 or 0x36), its node tree (model 0x20005) and its header's end
   (stage4_gun_end). Its update (8C0BC2E0) follows the part's mode: 1 runs its motion, turns it toward the ship and fires
   a burst of bolts round it every 6 frames; 2 turns it and runs its motion; 0 does nothing. Its draw (8C0BC204) is in
   the part's matrix, with its hit object in list 3 when the part is in mode 2. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "model.h"
#include "obj_draw.h"
#include "motion.h"
#include "aim.h"
#include "bolt.h"
#include "follow_fx.h"
#include "ikmath.h"
#include "shot.h"
#include "sound.h"
#include "spray.h"
#include "stage_bar.h"
#include "camera.h"
#include "stage4_set.h"
#include "stage4_gun.h"

extern Uint8 DAT_8c174e18;                  /* 8C174E18: the stage's setting (0, 1 or other: the bursts' size) */
extern Float DAT_8c0f6a40[2];               /* 8C0F6A40: the burst's scale (two floats, 1.75 each) */
extern HitPart DAT_8c0f6a48[];              /* 8C0F6A48: the gun's hit parts (side 0 of obj_make) */
extern HitPart DAT_8c0f6a50[];              /* 8C0F6A50: the gun's hit parts (side 1 of obj_make) */
extern void stage4_gun_end(void *work);       /* 8C0BC654: the gun's end: its node tree closed */
extern void FUN_8c0bc180(void *work);       /* 8C0BC180: the node hook set on the gun's node tree (not named) */
extern void stage4_part_hook_mat_2f4(void *work);       /* 8C0B8244: the part's node hook (its gun 0 turned off) */
extern void stage4_part_hook_mat_334(void *work);       /* 8C0B8258: the part's node hook (its gun 1 turned off) */
extern Sint32 __l_mods(Sint32 a, Sint32 b); /* 8C078228: a signed remainder */

/* 8C0BC204: a gun's draw: its model (0x20005, motion at its frame) in the part's matrix for its index, its draw result
   kept; in the part's mode 2, its hit object is added to list 3 at its place (z less the camera's distance) */
void stage4_gun_draw(void *work)
{
    Stage4Gun *g = work;
    Stage4Part *part = g->part;

    njPushMatrixEx();
    njSetMatrix(0, (Stage4Matrix *)((Uint8 *)part + 0x134 + 0x40 * g->index));
    g->drawn = (Uint8)obj_model_draw_nodes_motion(g->frame, 0xC0000001, 0x20005, (DrawObj *)&g->hit, g->nodes, g,
                                                  g->motion);
    njPopMatrixEx();
    if (part->motion == 2) {
        njPushMatrixEx();
        njTranslate(0, g->pos.x, g->pos.y, g->pos.z - (Float)DAT_8c1e7e90->dist);
        hit_list_add(3, &g->hit);
        njPopMatrixEx();
    }
}

/* 8C0BC2E0: a gun's update: a stage event for its hit object first. If the part is ending (its +0x30), the gun ends. If
   its hit points are out, the part's count drops (+0x3C), the gun rises 10 and bursts (kill_fx_b, a sound), its node
   hook is set and the part's draw flag for its index goes on, then it ends. Else by the part's mode (+0x2F): 1 runs its
   motion (motion_step), counts it once, turns it toward the ship (aim_turn_to) and every 6 frames fires a burst of
   bolts (the setting sets the size and spacing) with a follow; 2 turns it by 0x80 toward the ship and runs its motion;
   0 does nothing. */
void stage4_gun_update(void *work)
{
    Stage4Gun *g = work;
    Stage4Part *part = g->part;
    Sint32 n, k, step, count, ang;
    Float vec[3], scale[2];

    stage_bar_set(&g->hit);
    if (((Uint8 *)part)[0x30] == 0) {
        if (g->hit.hp == 0) {
            part->unk_3c = part->unk_3c - 1;
            g->pos.z = g->pos.z + 10.0f;
            kill_fx_b(0, (Uint8 *)&g->hit, &g->pos, &g->vel, 1.25f, 50);
            snd_shot_play(&g->pos, 0x10C);
            if (g->index == 0) {
                *(void **)((Uint8 *)part->nodes + 0x130) = stage4_part_hook_mat_2f4;
                *(Uint32 *)(*(Uint8 **)((Uint8 *)part->nodes + 0x13C) + 4) = 0;
            } else {
                *(void **)((Uint8 *)part->nodes + 0x158) = stage4_part_hook_mat_334;
                *(Uint32 *)(*(Uint8 **)((Uint8 *)part->nodes + 0x164) + 4) = 0;
            }
            (&part->draw_a)[g->index] = 1;
            task_end(g);
            return;
        }
        switch (part->unk_2f[0]) {
        case 1:
            g->fired = (Uint8)motion_step(0, 0x20005, g->motion, &g->frame, 0.5f);
            if (g->fired == 0) {
                return;
            }
            if (g->counted == 0) {
                ((Uint8 *)part)[0x41] = ((Uint8 *)part)[0x41] + 1;
                g->counted = g->counted + 1;
            }
            if (g->count < 24) {
                g->count = g->count + 1;
            }
            g->angle = aim_turn_to(2, &g->off.x, g->angle, g->count);
            n = g->timer;
            g->timer = (Sint16)(n + 1);
            if (__l_mods(n, 6) == 0) {
                if ((g->hit.team & 1) == 0) {
                    k = 0x22;
                } else {
                    k = 0x11;
                }
                if (DAT_8c174e18 == 0) {
                    step = 0x1800;
                    count = 5;
                } else if (DAT_8c174e18 == 1) {
                    step = 0x1000;
                    count = 7;
                } else {
                    step = 0xC00;
                    count = 7;
                }
                ang = g->angle - (count >> 1) * step;
                n = 0;
                if (count > 0) {
                    do {
                        polar_point(4.0f, ang, (NJS_POINT3 *)vec);
                        vec[0] = vec[0] + g->off.x;
                        vec[1] = vec[1] + g->off.y;
                        vec[2] = g->off.z;
                        bolt_aim_b(0.75f, k, (NJS_POINT3 *)vec, ang);
                        n = n + 1;
                        ang = ang + step;
                    } while (n < count);
                }
                scale[0] = DAT_8c0f6a40[0];
                scale[1] = DAT_8c0f6a40[1];
                if ((g->hit.team & 1) == 0) {
                    k = 4;
                } else {
                    k = 7;
                }
                follow_create(0, k << 16 | 0x1800000, g, &g->off.x, scale, g->angle);
            }
            break;
        case 2:
            g->fired = (Uint8)motion_step(2, 0x20005, g->motion, &g->frame, 0.5f);
            if (angle_diff(0x8000, g->angle) > 0) {
                g->angle = g->angle + 0x80;
            } else {
                g->angle = g->angle - 0x80;
            }
            break;
        default:
            break;
        }
    } else {
        task_end(g);
    }
}

/* 8C0BC660: makes a gun for a part (task stage4_gun_update, stage4_gun_draw, 0x8C, list 3): its header's end, its node
   tree (model 0x20005, hook 8C0BC180), its hit object (obj_make: team 0x35 for side 0, 0x36 for side 1, hp 120, power 1,
   parts 8C0F6A48 and 8C0F6A50); it starts with its angle 0x8000 and no motion. Index 0 or 1 is its place on the part;
   its motion is 1 for index 1. */
void stage4_gun_make(Stage4Part *part, Sint32 side, Sint32 index)
{
    Stage4Gun *g = task_create(stage4_gun_update, stage4_gun_draw, 0x8C, 3);

    if (g == 0) {
        return;
    }
    ((Task *)((Uint8 *)g - sizeof(Task)))->end = stage4_gun_end;
    g->nodes = model_nodes_open(0x20005);
    *(void **)((Uint8 *)g->nodes + 0x2C) = (void *)FUN_8c0bc180;
    g->index = (Uint8)index;
    g->counted = 0;
    g->part = part;
    g->timer = 0;
    g->fired = 0;
    g->motion = (Uint8)(index != 0 ? 1 : 0);
    g->frame = 0.0f;
    g->count = 0;
    g->drawn = 0;
    g->angle = 0x8000;
    g->unk_1c = 0;
    g->unk_24 = 0;
    obj_make(g, &g->hit, side == 0 ? 0x35 : 0x36, 120, 1, DAT_8c0f6a48, DAT_8c0f6a50);
    g->vel.x = 0.0f;
    g->vel.y = 0.0f;
    g->vel.z = 0.0f;
}

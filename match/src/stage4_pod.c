/* stage4_pod.c: stage 4's swinging pods, the second kind of piece on a part's two sides (stage4_part_init's later steps
   make them, 8C0BCA74): each is a task on list 3 with its hit object, its node tree (model 0x20006) whose start hook is
   stage4_pod_init (8C0BC754). Its update (8C0BC890) swings it between the two ends of its arc and fires wisps at the
   ship from its aim point (wisp_aim_a and piece_spawn) each time its timer runs out; its draw (8C0BC7C8) is in the
   part's matrix, with its hit object in list 3 when the part is in mode 2. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "model.h"
#include "obj_draw.h"
#include "ikmath.h"
#include "piece_fx.h"
#include "wisp.h"
#include "sound.h"
#include "spray.h"
#include "stage_bar.h"
#include "camera.h"
#include "stage4_set.h"
#include "stage4_pod.h"

extern NJS_POINT3 DAT_8c0f6a58;             /* 8C0F6A58: the first start point (0, 0, 0) */
extern NJS_POINT3 DAT_8c0f6a64;             /* 8C0F6A64: the second start point (0, 0, -4.75) */
extern Sint16 DAT_8c0f6a70[];               /* 8C0F6A70: the shot timers by the part's byte +0x28 (a table of 8 shorts) */

/* 8C0BC754: the pod's start values (the node tree's hook): its turn about Y, its place from the first start point (x and
   y by point_to_field, z zero) and its aim point from the second (the same way) */
void stage4_pod_init(void *work)
{
    Stage4Pod *g = work;
    NJS_POINT3 a = DAT_8c0f6a58;
    NJS_POINT3 b = DAT_8c0f6a64;

    njRotateY(0, g->angle);
    point_to_field(&a, (NJS_POINT2 *)&g->pos);
    g->pos.z = 0.0f;
    point_to_field(&b, (NJS_POINT2 *)&g->aim);
    g->aim.z = 0.0f;
}

/* 8C0BC7C8: a pod's draw: its model (0x20006) in the part's matrix for its index, its draw result kept; in the part's
   mode 2, its hit object is added to list 3 at its place (z less the camera's distance) */
void stage4_pod_draw(void *work)
{
    Stage4Pod *g = work;
    Stage4Part *part = g->part;

    njPushMatrixEx();
    njSetMatrix(0, (Stage4Matrix *)((Uint8 *)part + 0x1B4 + 0x40 * g->index));
    g->drawn = (Uint8)obj_model_draw_nodes(0x48000001, 0x20006, (DrawObj *)&g->hit, g->nodes, g);
    njPopMatrixEx();
    if (part->motion == 2) {
        njPushMatrixEx();
        njTranslate(0, g->pos.x, g->pos.y, g->pos.z - (Float)DAT_8c1e7e90->dist);
        hit_list_add(3, &g->hit);
        njPopMatrixEx();
    }
}

/* 8C0BC890: a pod's update: a stage event for its hit object first. If the part is ending (+0x30), the pod ends. If its
   hit points are out, the part's count drops (+0x3F), the pod bursts (kill_fx_b, a sound) and ends. Else, when the part is
   in mode 0 (+0x31 clear), its timer is set from the table (half of it while its swing is going down); else it swings by
   0x120 a frame between 0x8000 and -0x8000, turning back at either end, and each time its timer runs out it fires a wisp
   from its aim point at its angle and a piece, and its timer is reloaded from the table by the part's byte +0x28. */
void stage4_pod_update(void *work)
{
    Stage4Pod *g = work;
    Stage4Part *part = g->part;
    Uint16 hit_w;

    stage_bar_set(&g->hit);
    if (((Uint8 *)part)[0x30] == 0) {
        if (g->hit.hp == 0) {
            ((Uint8 *)part)[0x3F] = ((Uint8 *)part)[0x3F] - 1;
            kill_fx_b(0, (Uint8 *)&g->hit, &g->pos, &g->vel, 0.625f, 15);
            snd_shot_play(&g->pos, 0x10A);
            task_end(g);
            return;
        }
        if (part->unk_2f[2] == 0) {
            hit_w = (Uint16)DAT_8c0f6a70[((Uint8 *)part)[0x28]];
            if (g->flip == 0) {
                g->timer = (Sint16)(hit_w >> 1);
            } else {
                g->timer = 0;
            }
        } else {
            if (g->flip != 0) {
                g->angle = g->angle + 0x120;
                if (g->angle > 0x8000) {
                    g->angle = 0x8000 - (g->angle - 0x8000);
                    g->flip = g->flip ^ 1;
                }
            } else {
                g->angle = g->angle - 0x120;
                if (g->angle < -0x8000) {
                    g->angle = -0x10000 - g->angle;
                    g->flip = g->flip ^ 1;
                }
            }
            if (g->timer == 0) {
                wisp_aim_a(0.35f, (g->hit.team & 1) ? 17 : 34, &g->aim, g->angle);
                piece_spawn((g->hit.team & 1) ? 7 : 4, g, &g->aim, 0.25f, 20.0f);
                hit_w = (Uint16)DAT_8c0f6a70[((Uint8 *)part)[0x28]];
                g->timer = (Sint16)hit_w;
            } else {
                g->timer = g->timer - 1;
            }
        }
    } else {
        task_end(g);
    }
}

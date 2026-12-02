/* camera.c: the stage camera: its task (work 0xA8, list 1: cam_update, cam_draw), the goal it moves to and its
   view. The camera's work is DAT_8c1e7e90 (camera.h). */
#include "sdk.h"
#include "task.h"
#include "tween.h"
#include "camera.h"

extern void FUN_8c07cda8(Sint32 a, Sint32 b, Sint32 c, Sint32 d);  /* 8C07CDA8: the angles' upkeep (4 angles) */
extern StageCamWork *DAT_8c1e7e90;  /* the camera (camera.h); script.h has the partial StageCam for it */
extern void FUN_8c08b23c(void *work);                               /* 8C08B23C: the stage's camera task, outside this file */

/* 8C089DFC: the camera's place: its offset and angles make the matrix (the parent's vector first, then the
   rotations Y, X, Y, Z), the place is the point (0, 0, unk_94) in that view; the angles are copied to ang */
static void cam_place(StageCamWork *c)
{
    NJS_VECTOR pt;

    njPushMatrixEx();
    if (c->parent != 0) {
        njTranslateEx((NJS_VECTOR *)c->parent);
    }
    njRotateY(0, c->path_ang[1]);
    njRotateX(0, c->path_ang[0]);
    njRotateY(0, c->path_ang[3]);
    njRotateZ(0, c->path_ang[2]);
    njTranslate(0, c->off[0], c->off[1], c->off[2]);
    pt.x = 0.0f;
    pt.y = 0.0f;
    pt.z = c->unk_94;
    njCalcPointEx(&pt, (NJS_VECTOR *)c->pos);
    njPopMatrixEx();
    c->ang[0] = c->path_ang[0];
    c->ang[1] = c->path_ang[1];
    c->ang[2] = c->path_ang[2];
    c->ang[3] = c->path_ang[3];
    c->fov = c->unk_90;
}

/* 8C089F10: the view matrix from the place and the angles (turned back: the view is looked at from the place),
   kept in matrix for the draw */
static void cam_view_matrix(StageCamWork *c)
{
    njPushMatrixEx();
    njUnitMatrix(0);
    njRotateZ(0, 0xFFFFC000);
    njRotateZ(0, -c->ang[2]);
    njRotateY(0, -c->ang[3]);
    njRotateX(0, -c->ang[0]);
    njRotateY(0, -c->ang[1]);
    njTranslate(0, -c->pos[0], -c->pos[1], -c->pos[2]);
    njGetMatrix(&c->matrix);
    njPopMatrixEx();
}

/* 8C089FB4: the camera's update: its place and angles, and while frac is above 0 they move toward the goal
   (frac of the goal, the rest of the old); then the view matrix */
void cam_update(void *work)
{
    StageCamWork *c = work;
    CamGoal *g;
    Float f, k;

    c->unk_a4 = 0;
    c->unk_a0 = 0;
    cam_place(c);
    f = c->frac;
    if (0.0f < f) {
        g = c->goal;
        k = 1.0f - f;
        c->pos[0] = g->pos[0] * f + c->pos[0] * k;
        c->pos[1] = g->pos[1] * f + c->pos[1] * k;
        c->pos[2] = g->pos[2] * f + c->pos[2] * k;
        c->ang[0] = (Sint32)((Float)g->ang[0] * f + (Float)c->ang[0] * k);
        c->ang[1] = (Sint32)((Float)g->ang[1] * f + (Float)c->ang[1] * k);
        c->ang[2] = (Sint32)((Float)g->ang[2] * f + (Float)c->ang[2] * k);
        c->ang[3] = (Sint32)((Float)g->ang[3] * f + (Float)c->ang[3] * k);
    }
    FUN_8c07cda8(c->ang[0], c->ang[1], c->ang[2], c->ang[3]);
    cam_view_matrix(c);
}

/* 8C089EEC: the camera's draw: its perspective and its view matrix */
void cam_draw(void *work)
{
    StageCamWork *c = work;

    njSetPerspective(c->fov);
    njSetMatrix(0, &c->matrix);
}

/* 8C08A0E4: the second camera task's draw (list 1, its update 8C08B23C): when the camera is on, the perspective
   and a matrix turned a quarter (0xFFFFC000) about the view's axis */
void cam_draw_view(void *work)
{
    if (DAT_8c1e7e90->on == 1) {
        njSetPerspective(DAT_8c1e7e90->unk_04);
        njUnitMatrix(0);
        njRotateZ(0, 0xFFFFC000);
    }
}

/* 8C08A0A8: the camera goes to goal at once (frac 1.0) */
void cam_set_goal(CamGoal *goal)
{
    DAT_8c1e7e90->goal = goal;
    DAT_8c1e7e90->frac = 1.0f;
}

/* 8C08A0C4: the camera moves to its goal over frames (its frac tweens from 1.0 to 0.0, locked by the on byte+1) */
Tween *cam_move(Uint32 frames)
{
    StageCamWork *c = DAT_8c1e7e90;

    return tween_float_start(0.0f, 0, (Uint8 *)c + 1, &c->frac, frames);
}

/* 8C08A12C: the camera's end: the stage's camera is gone */
void cam_end(void)
{
    DAT_8c1e7e90 = 0;
}

/* 8C08A138: the stage's camera: its task (cam_update, cam_draw, work 0xA8, list 0; end cam_end) and the second
   task (FUN_8c08b23c, cam_draw_view, list 1), which it keeps in draw_task. The parent vector (0: none) and the
   defaults. It becomes DAT_8c1e7e90 */
void stage_cam_create_q(Sint32 parent)
{
    StageCamWork *c;

    c = task_create(cam_update, cam_draw, 0xA8, 0);
    ((Uint8 *)c)[-0x18] = 200;
    *(void **)((Uint8 *)c - 0xC) = cam_end;
    c->draw_task = task_create(FUN_8c08b23c, cam_draw_view, 0, 1);
    ((Uint8 *)c->draw_task)[-0x18] = 200;
    c->on = 0;
    c->unk_01[0] = 0;
    c->unk_04 = 0x2000;
    c->pos[0] = 0.0f;
    c->pos[1] = 0.0f;
    c->pos[2] = 0.0f;
    c->ang[0] = 0;
    c->ang[1] = 0;
    c->ang[2] = 0;
    c->ang[3] = 0;
    c->fov = 0x4000;
    c->unk_94 = 0.0f;
    c->unk_a4 = 0;
    c->unk_a0 = 0;
    c->off[0] = 0.0f;
    c->off[1] = 0.0f;
    c->off[2] = 0.0f;
    c->path_ang[0] = 0;
    c->path_ang[1] = 0;
    c->path_ang[2] = 0;
    c->path_ang[3] = 0;
    c->frac = 0.0f;
    c->goal = 0;
    c->parent = parent;
    DAT_8c1e7e90 = c;
}

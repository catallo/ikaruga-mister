/* camera.h: the stage camera (match/src/camera.c). Its work is DAT_8c1e7e90 (script.h's StageCam gives its first
   fields); the camera task (list 1) is made by stage_cam_create_q with cam_update and cam_draw. Its view matrix
   is built each frame from its angles and place, and it moves toward a goal (a path point) by a fraction. */
#ifndef CAMERA_H
#define CAMERA_H

#include "sdk.h"
#include "tween.h"

/* a path point the camera moves toward (its goal, +0x98 of the work): the angles, then the place */
typedef struct CamGoal {
    Sint32 ang[4];                  /* +0x00 .. +0x0C */
    Float pos[3];                   /* +0x10 .. +0x18 */
} CamGoal;

typedef struct StageCamWork {
    Uint8 on;                       /* +0x00 1 while the stage runs (stage_begin_q) */
    Uint8 unk_01[3];
    Sint32 unk_04;                  /* +0x04: 0x2000 when made */
    Sint32 dist;                    /* +0x08: the distance the view sits from the ship (the visibility test of object.c) */
    void *draw_task;               /* +0x0C: the second camera task (cam_draw_view), its work */
    Sint32 ang[4];                  /* +0x10: the angles the view was last built from (copied from +0x80) */
    Float pos[3];                   /* +0x20: the place, from cam_calc_point (the point (0, 0, unk_94) in the view) */
    Sint32 fov;                     /* +0x2C: the perspective (0x4000 when made; the path's fourth number) */
    Float matrix[16];               /* +0x30: the view matrix (njGetMatrix / njSetMatrix) */
    Sint32 parent;                  /* +0x70: a vector to offset the place by (0: none) */
    Float off[3];                   /* +0x74: the offset (njTranslate, before the rotations) */
    Sint32 path_ang[4];             /* +0x80: the path's angles, copied into ang by cam_matrix_set */
    Sint32 unk_90;                  /* +0x90: copied to fov by cam_update */
    Float unk_94;                   /* +0x94: the distance of the point cam_calc_point takes */
    CamGoal *goal;                  /* +0x98: the point it moves to (cam_set_goal) */
    Float frac;                     /* +0x9C: how far to the goal (1.0 at the goal); 0: not moving */
    Sint32 unk_a0, unk_a4;          /* +0xA0, +0xA4: cleared each frame by cam_update */
} StageCamWork;

extern StageCamWork *DAT_8c1e7e90;   /* 8C1E7E90: the camera's work */

void cam_update(void *work);
void cam_draw(void *work);
void cam_draw_view(void *work);     /* 8C08A0E4: the second camera task's draw (the sky's view) */
void cam_set_goal(CamGoal *goal);   /* 8C08A0A8: goes to it (frac 1.0) */
Tween *cam_move(Uint32 frames);     /* 8C08A0C4: the goal is reached over frames (a tween of frac) */
void cam_end(void);                 /* 8C08A12C: the camera's end: DAT_8c1e7e90 = 0 */
void stage_cam_create_q(Sint32 parent);   /* 8C08A138: the camera made for the stage (parent: a vector, or 0) */

#endif

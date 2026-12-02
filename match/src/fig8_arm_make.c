/* fig8_arm_make.c: the making of a figure-eight arm bolt (fig8_arm_make.h): its task (list 4, 0x88 bytes), placed at the
   given place, its centre there, its radius 5 growing by the speed, its angle and its turn as given, its sprite 0x1030C
   and its hit object (team the kind, hit points and power 1). */
#include "sdk.h"
#include "task.h"
#include "object.h"
#include "fig8_arm.h"
#include "fig8_arm_make.h"

extern HitPart DAT_8c11470c[];              /* 8C11470C: the arm bolt's two bounds of parts (not yet named) */

/* 8C0CC384: makes an arm bolt at place (x, y), turning about it: radius 5 and growing by speed a frame, its angle as
   given and its turn (the angle step) as given; its margin 60, its depth 1.0004, its sprite 0x1030C; its hit object
   of team kind, hp 1, power 1. Returns the bolt, or 0 when there is no task */
Fig8Arm *fig8_arm_make(Float speed, Uint32 kind, Float *place, Sint32 angle, Sint32 turn)
{
    Fig8Arm *a = task_create(fig8_arm_update, fig8_arm_draw, 0x88, 4);

    if (a != 0) {
        a->x = place[0];
        a->y = place[1];
        a->z = 0.0f;
        a->depth = 1.0004f;
        a->px = 0.0f;
        a->py = 0.0f;
        *(Sint32 *)a->unk_18 = 0;
        a->margin = 60.0f;
        a->draw_angle = 0;
        a->frame = 0;
        a->counter = 0;
        a->cx = a->x;
        a->cy = a->y;
        a->radius = 5.0f;
        a->radius_step = speed;
        a->angle = angle;
        a->angle_step = turn;
        a->sprite = 0x1030C;
        obj_init(&a->hit, (Uint8)kind, 1, 1, DAT_8c11470c, DAT_8c11470c);
    }
    return a;
}

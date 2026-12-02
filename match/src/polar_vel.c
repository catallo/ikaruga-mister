/* polar_vel.c: a part's velocity from a speed and its heading (8C0A7D18) */
#include "sdk.h"
#include "part.h"
#include "ikmath.h"
#include "polar_vel.h"

/* 8C0A7D18: the part's velocity (+0x10) set to the speed (fr4) at its heading (rot_y, +0x20): polar_point
   through the current matrix, which is pushed and popped around it */
void part_vel_polar(Part *p, Float speed)
{
    njPushMatrixEx();
    polar_point(speed, p->rot_y, &p->vel);
    njPopMatrixEx();
}

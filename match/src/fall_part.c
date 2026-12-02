/* fall_part.c: a falling part (family C): made from a record with no velocity sideways or forward and a speed down
   of DAT_8c200df4 - 0.125; each frame it goes down by its speed (fall_step) and ends once it is below 0 and its
   culled byte is set. */
#include "sdk.h"
#include "part.h"
#include "fall_part.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the falling speed to start from (not named yet) */

/* 8C0AC7BC: a falling part's step: its place goes down by its speed (vel.y) each frame; once it is below 0 and its
   culled byte (+0) is not 0, it ends (returns 1) */
Sint32 fall_step(void *work)
{
    Part *p = work;

    if (p->pos.y < 0.0f && p->culled != 0) {
        return 1;
    }
    p->pos.y = p->pos.y + p->vel.y;
    return 0;
}

/* 8C0AC7E8: makes a falling part from the record src (given on to part_c_make, with no room): its step fall_step, its
   velocity 0, DAT_8c200df4 - 0.125 down, 0. Returns the part or 0 */
PartC *fall_make(Sint32 *src)
{
    PartC *c = part_c_make(src, 0);

    if (c != 0) {
        c->step = fall_step;
        c->p.vel.x = 0.0f;
        c->p.vel.y = DAT_8c200df4 - 0.125f;
        c->p.vel.z = 0.0f;
    }
    return c;
}

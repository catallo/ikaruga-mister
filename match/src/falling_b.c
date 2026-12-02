/* falling_b.c: a family B part that falls: made from its record (part.h), it drifts sideways and falls at the frame's
   time a frame; its step ends it once it is below 0 with its culled byte set (falling_b.h) */
#include "sdk.h"
#include "part.h"
#include "falling_b.h"

#define FRAME_TIME (*(Float *)0x8C200DF4)       /* DAT_8c200df4: the frame's time */

/* 8C0B1DCC: makes a falling part from its record: a family B part with 2 bytes of room, its step falling_b_step, its
   velocity down the frame's time, and sideways by the record's drift (-drift when the record's flag byte at 0x39 is 0);
   its place is moved back by its velocity across times the record's speed (at +0x18) */
void falling_b_make(Float *src)
{
    PartB *b = part_b_make((Sint32 *)src, 2);

    if (b != 0) {
        Float speed = src[6];
        Float drift = src[7];

        b->step = falling_b_step;
        b->p.vel.y = FRAME_TIME;
        b->p.vel.z = 0.0f;
        if (((Uint8 *)src)[0x39] == 0) {
            b->p.vel.x = -drift;
        } else {
            b->p.vel.x = drift;
        }
        b->p.pos.x = -b->p.vel.x * speed + b->p.pos.x;
    }
}

/* 8C0B1D90: a falling part's step: ends (returns 1) once it is below 0 with its culled byte set; else it moves by its
   velocity and returns 0 */
Sint32 falling_b_step(void *work)
{
    PartB *b = work;

    if (b->p.pos.y < 0.0f && b->p.culled != 0) {
        return 1;
    }
    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    return 0;
}

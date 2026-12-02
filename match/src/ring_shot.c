/* ring_shot.c: the shots of a ring of eleven (ring_shot.h): a family B part made on a circle about a centre, its place
   put on the circle at its angle (ring_shot_place), and its step, which grows the circle and turns it a frame, and sets
   the part's speed to its move. */
#include "sdk.h"
#include "part.h"
#include "ikmath.h"
#include "ring_shot.h"

#define PART_B_KILL_BIT 2                       /* flags bit 1: not in the hit list */

/* 8C0C4EB4: puts a shot on its circle: x is the radius times sin of the angle, plus the centre's x; y the same with cos
   and the centre's y; z is the centre's z */
void ring_shot_place(PartB *b)
{
    RingShot *s = b->extra;
    Float radius = s->radius;
    Sint32 angle = s->angle;

    b->p.pos.x = radius * njSin(angle) + s->centre[0];
    b->p.pos.y = radius * njCos(angle) + s->centre[1];
    b->p.pos.z = s->centre[2];
}

/* 8C0C4F14: a shot's step: after its first sixteen frames it is in the hit list again (bit 1 of its flags cleared); a
   shot that is not yet hit (its culled byte 0) grows its circle and turns, and its speed is the move it made. Returns
   1 when it was culled (its draw answer not 0), which ends nothing here: the caller takes it as the part's answer. */
Sint32 ring_shot_step(void *work)
{
    PartB *b = work;
    RingShot *s = b->extra;
    Sint16 old = s->timer;

    s->timer = old + 1;
    if (old == 16) {
        b->flags = b->flags & ~PART_B_KILL_BIT;
    }
    if (b->p.culled != 0) {
        return 1;
    }
    s->radius = s->radius + 0.1625f;
    s->angle = s->angle + 0x180;
    b->p.vel.x = b->p.pos.x;
    b->p.vel.y = b->p.pos.y;
    ring_shot_place(b);
    b->p.vel.x = b->p.pos.x - b->p.vel.x;
    b->p.vel.y = b->p.pos.y - b->p.vel.y;
    return 0;
}

/* 8C0C4FB0: makes a shot on the circle about centre (3 floats: x, y, z) at angle: a family B part with 0x18 bytes of
   room, its step ring_shot_step, its centre and radius (6.25) and angle, its first frame's place, out of the hit list */
PartB *ring_shot_make(Sint32 *centre, Sint32 angle)
{
    PartB *b = part_b_make(centre, 0x18);

    if (b != 0) {
        RingShot *s = b->extra;

        b->step = ring_shot_step;
        b->p.vel.x = 0.0f;
        b->p.vel.y = 0.0f;
        b->p.vel.z = 0.0f;
        s->centre[0] = b->p.pos.x;
        s->centre[1] = b->p.pos.y;
        s->centre[2] = b->p.pos.z;
        s->radius = 6.25f;
        s->angle = angle;
        s->timer = 0;
        ring_shot_place(b);
        b->flags = b->flags | PART_B_KILL_BIT;
    }
    return b;
}

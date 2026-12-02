/* part_c_flight.c: the step of a family C part flying off (part_c_flight_make in part_launch.c; its extra room is a
   FlyExtra). State 0 (the part waits) goes to state 1 once the extra's float a1c is past the part's y. State 1 moves
   the part's x speed by 0.01 (a kind not 0) or -0.01 (kind 0), raises its y speed by 0.0125 to at most -0.1, and turns
   it about Y (rot_z) by its x speed times 6000, clamped to +-0x21000 and averaged with its turn before; a part that is
   culled ends here (returns 1). Then its place moves by its speed. Returns 0 (not ended). */
#include "sdk.h"
#include "part.h"
#include "part_launch.h"
#include "part_c_flight.h"

/* 8C0A8404: the flying part's step */
Sint32 part_c_flight_step(void *work)
{
    PartC *c = work;
    FlyExtra *x = c->extra;
    Sint32 old, turn;

    if (c->unk_68 == 0) {
        if (x->a1c > c->p.pos.y) {
            c->unk_68 = 1;
        }
    } else if (c->unk_68 == 1) {
        if (x->kind != 0) {
            c->p.vel.x = c->p.vel.x + 0.01f;
        } else {
            c->p.vel.x = c->p.vel.x - 0.01f;
        }
        c->p.vel.y = c->p.vel.y + 0.0125f;
        if (c->p.vel.y > -0.1f) {
            c->p.vel.y = -0.1f;
        }
        old = (Sint32)c->p.rot_z;
        turn = old + (Sint32)(c->p.vel.x * 6000.0f);
        if (turn < -0x21000) {
            turn = -0x21000;
        }
        if (turn > 0x21000) {
            turn = 0x21000;
        }
        c->p.rot_z = (Sint32)((Float)old * 0.5f + (Float)turn * 0.5f);
        if (c->p.culled != 0) {
            return 1;
        }
    }
    c->p.pos.x = c->p.pos.x + c->p.vel.x;
    c->p.pos.y = c->p.pos.y + c->p.vel.y;
    c->p.pos.z = c->p.pos.z + c->p.vel.z;
    return 0;
}

/* fork_step.c: a fork's step (the step of its family B part, called each frame: fork.c makes the fork). A fork lets go of
   its control task once that task is dying; its flag (link +2) goes on when the stage's section is 2 or the stage's flag 4
   is set, and it ends (1) while that flag is on and it is out of view. Else it joins the hit list after 16 frames; its
   speed down by 0.0035 a frame and its place moved by its speed; it bounces off the floor at -37.5 (its speed times -0.925,
   its flag on after the bounce) and off the walls at +-22.5 (its x speed turned). */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "script.h"
#include "fork.h"

/* 8C0B36C4: a fork's step (work: its PartB, its link at +0x78). Returns 1 to end the fork, else 0 */
Sint32 fork_step(void *work)
{
    PartB *w = work;
    ForkLink *o = w->extra;
    Uint16 n;

    if (o->parent != 0 && ((Task *)o->parent - 1)->dying != 0) {
        o->parent = 0;
    }
    if (o->unk_02 == 0) {
        if (stage_state_q.section == 2 || (stage_state_q.flags[6] & 4) != 0) {
            o->unk_02 = 1;
        }
    }
    if (o->unk_02 != 0 && w->p.culled != 0) {
        return 1;
    }
    n = o->unk_00;
    o->unk_00 = n + 1;
    if (n > 16) {
        w->flags = w->flags & 0xFD;
    }
    w->p.vel.y = w->p.vel.y + (-0.0035f);
    w->p.pos.x = w->p.pos.x + w->p.vel.x;
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    if (w->p.pos.y < -37.5f) {
        if (o->unk_02 == 0) {
            w->p.pos.y = (-37.5f - w->p.pos.y) + -37.5f;
            w->p.vel.y = (-w->p.vel.y) * 0.925f;
            o->unk_03 = o->unk_03 + 1;
            if (o->unk_03 >= 1) {
                o->unk_02 = 1;
            }
        }
    }
    if (w->p.vel.x > 0.0f) {
        if (w->p.pos.x > 22.5f) {
            w->p.pos.x = 22.5f - (w->p.pos.x - 22.5f);
            w->p.vel.x = -w->p.vel.x;
        }
    } else {
        if (w->p.pos.x < -22.5f) {
            w->p.pos.x = (-22.5f - w->p.pos.x) + -22.5f;
            w->p.vel.x = -w->p.vel.x;
        }
    }
    return 0;
}

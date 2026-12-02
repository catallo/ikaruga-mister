/* aim_drift.c: a part that aims at the ship and drifts off on that heading. State 0 waits 16 frames; state 1 turns its
   angle half way to the aim each frame for 16 frames, then sets its angle to the aim; state 2 drifts: each frame its speed
   goes up by 0.05 to 1 and it moves by it on its angle, until it is culled. Its speed slows (times 0.875) while it turns. */
#include "sdk.h"
#include "part.h"
#include "aim_drift.h"
#include "aim.h"
#include "shot.h"
#include "ikmath.h"

/* 8C0C04A0: an aim drift part's step (see the file's comment). Returns 1 once culled in state 2, else 0 */
Sint32 aim_drift_step(void *work)
{
    PartC *p = work;
    AimDriftExtra *e = p->extra;
    Uint16 n;
    Sint32 d;
    Sint32 aim;

    if (p->unk_68 == 0) {
        n = e->counter;
        e->counter = n + 1;
        if (n > 15) {
            e->counter = 0;
            p->unk_68 = p->unk_68 + 1;
        }
    } else if (p->unk_68 == 1) {
        n = e->counter;
        e->counter = n + 1;
        if (n <= 16) {
            aim = aim_angle(2, (Float *)&p->p.pos);
            d = angle_diff(aim, (Uint16)p->p.rot_y);
            if (d < 0) {
                d = -((-d) >> 1);
            } else {
                d = d >> 1;
            }
            p->p.rot_y = p->p.rot_y + d;
        } else {
            p->p.rot_y = aim_angle(2, (Float *)&p->p.pos);
            e->speed = 0.0f;
            e->counter = 0;
            p->frame = 0.0f;
            p->motion_flags = 0;
            p->motion = 2;
            p->unk_68 = p->unk_68 + 1;
        }
        p->p.vel.x = p->p.vel.x * 0.875f;
        p->p.vel.y = p->p.vel.y * 0.875f;
    } else if (p->unk_68 == 2) {
        if (p->p.culled != 0) {
            return 1;
        }
        if (e->speed < 1.0f) {
            e->speed = e->speed + 0.05f;
        }
        polar_point(e->speed, p->p.rot_y, &p->p.vel);
    }
    p->p.pos.x = p->p.pos.x + p->p.vel.x;
    p->p.pos.y = p->p.pos.y + p->p.vel.y;
    return 0;
}

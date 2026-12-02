/* fig8_burst.c: the figure-eight controller's second ring phase (fig8_burst.h): after 60 frames its turn's step is set by
   the setting, its place turns to a random one up high (sines of the angle), and it throws rings of 34 arm bolt pairs, a
   ring every 32 frames, the kind and speed switching by side each ring; the stage's flag 4 slows the turn. */
#include "sdk.h"
#include "ship_aim.h"
#include "fig8_burst.h"

extern Uint32 rand16(void);                     /* 8C079530 */
extern Float rand_f(void);                      /* 8C07954C */
extern Uint8 stage_state_q[];                   /* 8C1E7D24: the stage's state (byte 0x2C: bit 2 slows the turn) */
extern Uint8 DAT_8c174e18;                      /* 8C174E18: the stage's setting (0, 1 or 2) */
extern void FUN_8c0cc384(Float speed, Uint32 kind, Float *place, Sint32 angle, Sint32 offset); /* 8C0CC384: an arm bolt made (not named here) */

/* 8C0CA928: the step: with the stage's flag 4 the turn's step is down 0x100 (at least 0x80) in every phase past 1. Phase 0
   picks the side and goes on to phase 1, which after 60 frames sets the step by the setting (0x100, 0x100 or 0x180).
   Phase 2 raises the step by 0x10 (to 0x200), sets the angle to 0, keeps the place and picks the target (x by the place's
   side of 0, y near 22.5); phase 3 turns the angle by the step, the place going to the target by its sine; at 16384 it is
   there. Phase 4 throws, every 32 frames, 34 pairs of arm bolts round the ring (kind and speed by the side and the ring's
   parity) and, every second ring, goes back to phase 2. The aim and the frame count each step */
void fig8_burst_step(Fig8Burst *c)
{
    if (c->phase >= 2 && (stage_state_q[0x2C] & 4) != 0) {
        c->step = c->step - 0x100;
        if (c->step <= 0x80) {
            c->step = 0x80;
        }
    }
    switch (c->phase) {
    case 0:
        c->side = rand16() & 1;
        c->rounds = 0;
        c->phase = c->phase + 1;
        /* falls into phase 1 in the same step */
    case 1:
        if (c->frame < 60) {
            break;
        }
        if (DAT_8c174e18 == 0) {
            c->step = 0x80;
            c->step = 0x100;
        } else if (DAT_8c174e18 == 1) {
            c->step = 0x100;
        } else {
            c->step = 0x180;
        }
        c->phase = c->phase + 1;
        break;
    case 2:
        c->step = c->step + 0x10;
        if (c->step > 0x200) {
            c->step = 0x200;
        }
        c->angle = 0.0f;
        c->start[0] = c->x;
        c->start[1] = c->y;
        c->start[2] = c->z;
        if (c->x > 0.0f) {
            c->target_x = rand_f() * 5.0f - 12.5f;
        } else {
            c->target_x = rand_f() * 5.0f + 12.5f;
        }
        c->target_y = rand_f() * 2.5f + 22.5f;
        c->phase = c->phase + 1;
        break;
    case 3:
        c->angle = c->angle + (Float)c->step;
        if (16384.0f <= c->angle) {
            c->timer = 0;
            c->x = c->target_x;
            c->y = c->target_y;
            c->phase = c->phase + 1;
        } else {
            Float s = njSin((Sint32)c->angle);
            Float k = 1.0f - s;

            c->x = s * c->target_x + c->start[0] * k;
            c->y = s * c->target_y + c->start[1] * k;
        }
        break;
    case 4:
        if ((c->timer & 0x1F) == 0) {
            Uint32 kind;
            Float speed;
            Sint32 i;
            Sint32 angle;

            if ((c->rounds & 1) == 0) {
                kind = c->side == 0 ? 0x22 : 0x11;
                speed = 0.3f;
            } else {
                kind = c->side == 0 ? 0x11 : 0x22;
                speed = 0.7f;
            }
            angle = 0;
            for (i = 0; i < 34; i++) {
                FUN_8c0cc384(speed, kind, &c->x, angle, 0x140);
                FUN_8c0cc384(speed, kind, &c->x, angle, -0x140);
                angle = angle + 0x787;
            }
            c->rounds = c->rounds + 1;
            if ((c->rounds & 1) == 0) {
                c->phase = 2;
            }
        }
        c->timer = c->timer + 1;
        break;
    }
    c->aim = aim_at_players(&c->x);
    c->frame = c->frame + 1;
}

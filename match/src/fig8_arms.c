/* fig8_arms.c: the figure-eight controller's arms phase (fig8_arms.h, the controller's state 7): its place turns from its
   start to a target over a half turn of angle (the sines, and the aim at the ships), then a burst of arm bolts every 64
   frames (FUN_8c0cc384, two a bolt, a kind by the bolt's index) round the ring, the burst's count growing by two
   each time. */
#include "sdk.h"
#include "fig8_arms.h"

extern Sint32 aim_at_players(Float *pos);       /* 8C0CA394: the angle to the ships' aim point */
extern Uint32 rand16(void);                     /* 8C079530 */
extern Uint8 stage_state_q[];                   /* 8C1E7D24: the stage's state (byte 0x2C: bit 2 cuts the count, bit 1 not here) */
extern Uint8 DAT_8c174e18;                      /* 8C174E18: the stage's setting (0, 1 or 2) */
extern void FUN_8c0cc384(Float speed, Uint32 kind, Float *place, Sint32 angle, Sint32 offset); /* 8C0CC384: an arm bolt made, at speed 0.25 (not named here) */

/* 8C0CACF4: the arms phase's step: phase 0 starts the ring (a random bit, its start place, the target (0, 22.5)) and goes
   on in the same step to phase 1, which turns the ring: its angle up 128 a frame, the place between the start and the
   target by the sine of the angle, the aim from there; at 16384 the ring is at its target, its count set by the setting
   (10, 20 or 30), its aim 0x8000, and phase 2 begins. Phase 2 bursts every 64 frames, the count less 16 by the stage's
   flag 4 (at least 10), and two more arms each burst. Later phases only count the frame. The frame counter goes up each
   step */
void fig8_arms_step(void *work)
{
    Fig8Ctl *c = work;

    if (c->phase == 0) {
        c->side = rand16() & 1;
        c->unk_b8 = 0;
        c->rounds = 0;
        c->angle = 0.0f;
        c->start[0] = c->x;
        c->start[1] = c->y;
        c->start[2] = c->z;
        c->target_x = 0.0f;
        c->target_y = 22.5f;
        c->phase = c->phase + 1;
    } else if (c->phase != 1) {
        if (c->phase == 2) {
            if ((stage_state_q[0x2C] & 4) != 0) {
                c->count = c->count - 16;
                if (c->count < 10) {
                    c->count = 10;
                }
            }
            if ((c->timer & 0x3F) == 0) {
                Uint32 angle = rand16();
                Sint32 step = 0x10000 / c->count;
                Sint32 i;

                for (i = 0; i < c->count; i++) {
                    Uint32 kind = (i % 4) < 2 ? 0x11 : 0x22;

                    FUN_8c0cc384(0.25f, kind, &c->x, angle, 0x40);
                    FUN_8c0cc384(0.25f, kind, &c->x, angle, -0x40);
                    angle = angle + step;
                }
                c->rounds = c->rounds + 1;
                c->count = c->count + 2;
            }
            c->timer = c->timer + 1;
        }
        c->frame = c->frame + 1;
        return;
    }
    /* phase 1: the ring turns (also run in the step that starts it) */
    c->angle = c->angle + 128.0f;
    if (16384.0f <= c->angle) {
        if (DAT_8c174e18 == 0) {
            c->count = 10;
        } else if (DAT_8c174e18 == 1) {
            c->count = 20;
        } else if (DAT_8c174e18 == 2) {
            c->count = 30;
        }
        c->timer = 0;
        c->x = c->target_x;
        c->y = c->target_y;
        c->aim = 0x8000;
        c->phase = c->phase + 1;
    } else {
        Float s = njSin((Sint32)c->angle);
        Float k = 1.0f - s;
        Sint32 a;

        c->x = s * c->target_x + c->start[0] * k;
        c->y = s * c->target_y + c->start[1] * k;
        a = aim_at_players(&c->x);
        if (a < 0) {
            a = a + 0x10000;
        }
        c->aim = (Sint32)(s * 32768.0f + (Float)a * k);
    }
    c->frame = c->frame + 1;
}

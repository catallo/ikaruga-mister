/* burst_piece.c: a burst piece's update (burst_piece.h). Its draw is burst_piece_draw (ring11_burst.c). */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "motion.h"
#include "sound.h"
#include "bolt.h"
#include "debris.h"
#include "stage_bar.h"
#include "script.h"
#include "ring11_burst.h"
#include "burst_piece.h"

extern Sint32 rand16(void);                    /* 8C079530 */
extern Float rand_f(void);                     /* 8C07954C: -1 to 1 */

/* 8C0C456C: a burst piece's update: its stage event (stage_bar_set); at no hit points left it bursts (piece_end_burst: 21
   bullets of speed 2, a spray of 150, the chain; falling at 0.5), a sound, a new ring (ring11_make) and ends. Else state 0
   brings it in (the angle up by 0xC0 to 0x4000: its place and its spin on the curve; at 0x3000 it starts firing and its
   sound; the swing shrinks to 15); state 1 settles (the angle up by 0x80 to 0x8000). Once it has arrived and the stage is
   past 13750 it falls (ending when its model is not shown). Every frame it swings (its x the swing's sine times its
   size, negated on side 1), sets the four points, fires eight bolts every other frame while firing (two sets of four, a
   turn apart) and four debris in state 1 and on, then steps its motion and moves its sound */
void burst_piece_update(void *work)
{
    BurstPiece *w = work;
    NJS_POINT3 vel;
    Float a, s, rf;
    Sint32 ang, neg;
    Uint32 ra;

    stage_bar_set(&w->hit);
    if (w->hit.hp == 0) {
        vel.x = 0.0f;
        vel.y = -0.5f;
        vel.z = 0.0f;
        w->pos.z = 0.0f;
        piece_end_burst(0, (Uint8 *)&w->hit, &w->pos, &vel, 150, 2.0f);
        snd_shot_play(&w->pos, 13);
        ring11_make((Uint8 *)w);
        task_end(w);
        return;
    }
    if (w->state == 0) {
        w->angle = w->angle + 0xC0;
        if (w->amp > 15.0f) {
            w->amp = w->amp - 0.5f;
        }
        if (w->angle > 0x3000) {
            w->firing = 1;
            if (w->port == -1) {
                w->port = snd_shot_play(&w->pos, 0x100);
            }
        }
        if (w->angle < 0x4000) {
            a = 1.0f - njSin(w->angle);
            w->pos.y = a * 12.5f + (1.0f - a) * 17.5f;
            w->pos.z = a * 15.0f + (1.0f - a) * -2.5f;
            w->spin_base = (Sint32)(a * -65536.0f);
        } else {
            w->pos.y = 17.5f;
            w->pos.z = -2.5f;
            w->spin_base = 0;
            w->angle = 0;
            w->arrived = 1;
            w->state = w->state + 1;
        }
    } else if (w->state == 1) {
        w->angle = w->angle + 0x80;
        if (w->angle < 0x8000) {
            njCos(w->angle);
            w->spin_base = 0;
        } else {
            w->spin_base = 0;
            w->unk_76 = 0;
            w->state = w->state + 1;
        }
    }
    if (w->arrived != 0 && stage_state_q.pos > 13750.0f) {
        if (w->dead != 0) {
            task_end(w);
            return;
        }
        w->vy = w->vy + 0.00675f;
        w->pos.y = w->pos.y + w->vy;
    }
    w->vx = w->pos.x;
    w->swing = w->swing + 0x160;
    w->pos.x = w->amp * njSin(w->swing);
    if ((w->flags & 1) != 0) {
        w->pos.x = -w->pos.x;
    }
    w->vx = w->pos.x - w->vx;
    w->spin = (Sint32)(njCos(w->swing) * -1024.0f + (Float)w->spin_base);
    if ((w->flags & 1) != 0) {
        w->spin = -w->spin;
    }
    w->pts[0].x = w->pos.x - 2.5f;
    w->pts[0].y = w->pos.y - 1.5f;
    w->pts[0].z = 0.0f;
    w->pts[1].x = w->pos.x + 2.5f;
    w->pts[1].y = w->pos.y - 1.5f;
    w->pts[1].z = 0.0f;
    w->pts[2].x = (w->pos.x - 11.25f) + njSin(w->swing) * 1.25f;
    w->pts[2].y = w->pos.y + 5.75f;
    w->pts[2].z = 0.0f;
    w->pts[3].x = (w->pos.x + 11.25f) - njSin(w->swing + 0x8000) * 1.25f;
    w->pts[3].y = w->pos.y + 5.75f;
    w->pts[3].z = 0.0f;
    if (w->firing != 0) {
        if ((w->tick & 1) != 0) {
            ang = w->fire_angle;
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[2], ang);
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[2], ang + 0x4000);
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[2], ang + 0x8000);
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[2], ang + 0xC000);
            neg = -w->fire_angle;
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[3], neg);
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[3], neg + 0x4000);
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[3], neg + 0x8000);
            bolt_aim_c(1.5f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[3], neg + 0xC000);
            w->fire_angle = w->fire_angle + 0x200;
        }
        w->tick = w->tick + 1;
    }
    if (w->state != 0) {
        rf = rand_f();
        ra = rand16();
        debris_create_at(rf * 0.25f + 0.75f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[0], (ra & 0x3FFF) + 0x6000);
        rf = rand_f();
        ra = rand16();
        debris_create_at(rf * 0.25f + 0.75f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[0], (ra & 0x7FFF) + 0x4000);
        rf = rand_f();
        ra = rand16();
        debris_create_at(rf * 0.25f + 0.75f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[1], (ra & 0x3FFF) + 0x6000);
        rf = rand_f();
        ra = rand16();
        debris_create_at(rf * 0.25f + 0.75f, (w->hit.team & 1) ? 0x11 : 0x22, &w->pts[1], (ra & 0x7FFF) + 0x4000);
    }
    w->done = motion_step(w->mflags, 0x20000, w->motion, &w->frame, 1.0f);
    if (w->port != -1) {
        snd_shot_move(w->port, &w->pos);
    }
}

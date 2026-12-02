/* fig8_spark_step.c: a figure-eight controller's spark's update (fig8_spark_step.h): it flies with its owner for a while,
   then homes on the ship's place, turning toward it by a growing step, its speed swelling and falling on a sine, and drops
   grow bolts as it goes; it bursts when hit or when its owner says, and is ended at the view's edge */
#include "sdk.h"
#include "aim.h"
#include "ikmath.h"
#include "kill_burst.h"
#include "task.h"
#include "grow_bolt.h"
#include "fig8_spark_step.h"

extern Uint8 *ships_q[2];                    /* the two ships (player_update.c) */
extern Float rand_f(void);                   /* 8C07954C */
extern Sint32 angle_diff(Sint32 a, Sint32 b);    /* 8C088B00 */

/* 8C0C9980: a spark's update. Ended at the view's edge (past 32.5 by 42.5) after its first 0x200 frames when it is not of
   the side bit; with its owner's byte +0x13A or its own hit flag it bursts (kill_burst) and ends. Else the aim point
   eases to the ship's place; state 0: it moves with its owner and, after 60 frames (at once with the side bit), its glow
   starts, its scale 0.25 and its sine's angle set, and it homes; state 1: its scale up to 1, its turn step up (or down),
   its heading turned toward the aim, its speed on a sine, and a grow bolt for each 4 of speed. Its move is the speed
   along its heading; its glow's sprite and size change each second frame */
void fig8_spark_update(void *work)
{
    Fig8SparkWork *w = work;

    if (w->side_bit == 0 && w->timer > 0x1FF &&
        (w->pos[0] < -32.5f || w->pos[0] > 32.5f || w->pos[1] < -42.5f || w->pos[1] > 42.5f)) {
        task_end(w);
        return;
    }
    if (w->owner[0x13A] != 0 || (w->hit.flag & 0x80) != 0) {
        kill_burst(2.0f, 0xC2, (NJS_POINT3 *)w->pos, (NJS_POINT3 *)w->move, 0xFFFF);
        task_end(w);
        return;
    }
    w->aim[0] = *(Float *)(ships_q[w->ship] + 0x60) * 0.05f + w->aim[0] * 0.95f;
    w->aim[1] = *(Float *)(ships_q[w->ship] + 0x64) * 0.05f + w->aim[1] * 0.95f;
    w->aim[2] = *(Float *)(ships_q[w->ship] + 0x68) * 0.05f + w->aim[2] * 0.95f;
    if (w->state == 0) {
        w->pos[0] = w->pos[0] + *(Float *)(w->owner + 0x2C);
        w->pos[1] = w->pos[1] + *(Float *)(w->owner + 0x30);
        if (w->timer > 60 || w->side_bit != 0) {
            w->glow = 1;
            w->scale = 0.25f;
            if (w->side_bit == 0) {
                w->wave = 0xC000;
            } else {
                w->wave = 0x4000;
            }
            w->state = w->state + 1;
        }
    } else if (w->state == 1) {
        Sint32 target;
        Sint32 d;
        Sint32 half;

        if (w->scale < 1.0f) {
            w->scale = w->scale + 0.05f;
        }
        if (w->timer < 0x1FF) {
            if (w->turn < 0x400) {
                w->turn = w->turn + 0x20;
            }
        } else if (w->side_bit == 0 && w->turn > 0) {
            w->turn = w->turn - 0x10;
        }
        target = aim_turn((Sint32)w->pos, w->angle, w->turn,
                          (Sint32)(atan2f(-(w->aim[0] - w->pos[0]), w->aim[1] - w->pos[1]) * 10430.381f));
        d = angle_diff(w->angle, target);
        half = (d < 0 ? -d : d) >> 1;
        if (d >= 0) {
            half = -half;
        }
        w->angle = w->angle + half;
        w->move_a = w->move_a + d * 4;
        if (w->side_bit == 0) {
            w->wave = w->wave + 0x200;
        } else {
            w->wave = w->wave + 0x100;
        }
        w->speed = njSin(w->wave) * (w->speed_hi - w->speed_lo) * 0.5f + (w->speed_hi + w->speed_lo) * 0.5f;
        w->bolt_acc = w->bolt_acc + w->speed;
        if (w->bolt_acc > 4.0f) {
            Uint32 team = w->kind == 0 ? 0x11 : 0x22;

            grow_bolt_make(team, (NJS_POINT2 *)w->pos, 0x180, w->angle);
            w->bolt_acc = w->bolt_acc - 4.0f;
        }
    }
    polar_point(w->speed, w->angle, (NJS_POINT3 *)w->move);
    w->pos[0] = w->pos[0] + w->move[0];
    w->pos[1] = w->pos[1] + w->move[1];
    if (w->glow != 0 && (w->timer & 1) == 0) {
        Float s;

        w->sprite = 0x10708 + ((w->timer >> 1) & 3);
        s = rand_f() * 0.25f + 1.25f;
        w->scale_y = s;
        w->scale_x = s;
    }
    w->timer = w->timer + 1;
}

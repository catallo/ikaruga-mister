/* boss_wheel.c: the boss wheel (boss_wheel.h): its draw (boss_wheel_draw), an arm's burst (boss_wheel_burst) and its
   state machine (boss_wheel_steps) */
#include "sdk.h"
#include "bullet.h"
#include "sound.h"
#include "model.h"
#include "game.h"
#include "motion.h"
#include "ikmath.h"
#include "boss_wheel.h"

extern Sint32 rand16(void);                            /* 8C079530 */
extern Sint32 __l_mods(Sint32 a, Sint32 b);           /* the compiler's signed remainder (8C078228) */

/* 8C0B9418: the wheel's draw (its task's draw; the work is the wheel). With the core's flag 0x26 set: the core's matrix
   is set, and the wheel's place is point_to_field of the origin. Then the ring's 16 points: each is point_to_field of
   (0, 10, 12) turned round by 0x1000 more than the last (its z 1.0004), and where the flag at 0x3B1 is set its matrix
   is got, at (0, 12.5, 12). The wheel's model (0x20000) is drawn turned by its turn. Then each lit arm is drawn with its
   nodes: at its offset and its radius (-z), turned by its angle, scaled by its radius over the motion's last frame
   (0 past a radius of 16); the arms are 0x3333 apart */
void boss_wheel_draw(BossWheel *w)
{
    Float scale;
    Uint8 i;

    if (U8(w->core->flag_26) != 0) {
        NJS_POINT3 origin = {0.0f, 0.0f, 0.0f};
        NJS_POINT3 top = {0.0f, 10.0f, 12.0f};
        NJS_POINT3 hold = {0.0f, 12.5f, 12.0f};

        njPushMatrixEx();
        njSetMatrix(0, (NJS_MATRIX *)((Uint8 *)w->core + 0xB4));
        point_to_field(&origin, (NJS_POINT2 *)&w->pos);
        njPushMatrixEx();
        njRotateY(0, w->turn + 0x800);
        for (i = 0; i < 16; i++) {
            point_to_field(&top, (NJS_POINT2 *)&w->pts[i]);
            w->pts[i].z = 1.0004f;
            if (U8(w->mat_on) != 0) {
                njPushMatrixEx();
                njTranslateEx(&hold);
                njGetMatrix((NJS_MATRIX *)w->mat[i]);
                njPopMatrixEx();
            }
            njRotateY(0, 0x1000);
        }
        njPopMatrixEx();
        njPushMatrixEx();
        njRotateY(0, w->turn);
        model_draw(0x40000000, 0x20000);
        njPopMatrixEx();
        njPushMatrixEx();
        njRotateY(0, w->angle);
        for (i = 0; i < 5; i++) {
            if (U8(w->lit[i]) != 0) {
                njPushMatrixEx();
                if (w->rad[i] <= 16.0f) {
                    scale = w->rad[i] * motion_last(0x20003, 0) / 16.0f;
                } else {
                    scale = 0.0f;
                }
                njTranslate(0, 0.0f, w->yoff[i], -w->rad[i]);
                njRotateX(0, (Sint32)w->ang[i]);
                njRotateZ(0, (Sint32)w->ang[i]);
                model_draw_nodes_motion(scale, 0x40000000, 0x20003, w->nodes[i], w, 0);
                njPopMatrixEx();
            }
            njRotateY(0, 0x3333);
        }
        njPopMatrixEx();
        njPopMatrixEx();
    }
}

/* 8C0B96C4: an arm's burst: the arm's point (its radius less 13.5, on the wheel's angle plus the arm's turn of 0x3333),
   at the arm's offset in z; 21 bullets from it at speed 1.75 (bullet_burst_b); its sound (0x10A for arm 4, else 0x10C);
   the arm's flag goes off */
void boss_wheel_burst(BossWheel *w, Sint32 arm)
{
    NJS_POINT3 in;
    NJS_POINT3 out;
    NJS_POINT3 pos;
    NJS_POINT3 vel;

    njPushMatrixEx();
    njTranslateEx(&w->pos);
    njRotateZ(0, w->angle + arm * 0x3333);
    in.x = 0.0f;
    in.y = -w->rad[arm] - 13.5f;
    in.z = 0.0f;
    njCalcPointEx(&in, &out);
    njPopMatrixEx();
    pos.x = out.x;
    pos.y = out.y;
    pos.z = w->yoff[arm];
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    bullet_burst_b(&pos, &vel, 21, 1.75f, 1.75f);
    if (arm == 4) {
        snd_shot_play(&pos, 0x10A);
    } else {
        snd_shot_play(&pos, 0x10C);
    }
    w->lit[arm] = 0;
}

/* 8C0B9D30: the wheel's state machine (its state at +0x0B, its count at +0x0C, its timer at +0x12), run each frame by the
   wheel's update. 0: waits for the core's angle to pass 0x6000. 1: every 16 frames the arms' shots (two, at the angle's
   turn, the fire's height from the timer); after 21 shots, on. 2: waits 64 frames. 3: every 100 frames, six shots from
   the arms (the sign by a random bit), three times, then on. 4: waits 128 frames, the timer to 0. 5: every 16 frames,
   shots from both kinds (twenty times), then on. Past 5 nothing. */
void boss_wheel_steps(BossWheel *w)
{
    Uint8 c;
    Sint32 angle;
    Sint32 a;
    Float y;

    switch (w->state) {
    case 0:
        if (w->core->angle > 0x6000) {
            w->count = 0;
            w->state = w->state + 1;
        }
        break;
    case 1:
        c = w->count;
        w->count = c + 1;
        if ((c & 0xF) == 0) {
            if (w->timer > 3) {
                y = 55.15f - (Float)(w->timer - 3) * 1.45f;
            } else {
                y = 55.15f;
            }
            angle = -(w->core->angle + 0x800);
            FUN_8c0bbf74(0, w, angle, 0xA0, y);
            FUN_8c0bbf74(0, w, angle, -0xA0, y);
            w->timer = w->timer + 1;
            if (w->timer == 21) {
                w->timer = 0;
                w->count = 0;
                w->state = w->state + 1;
            }
        }
        break;
    case 2:
        c = w->count;
        w->count = c + 1;
        if (c == 64) {
            w->count = 0;
            w->state = w->state + 1;
        }
        break;
    case 3:
        c = w->count;
        w->count = c + 1;
        if (__l_mods(c, 100) == 0) {
            a = (rand16() & 1) ? 0xA0 : -0xA0;
            angle = -(w->core->angle + 0x800);
            FUN_8c0bc138(1, 1, w, angle, a, 46.25f);
            FUN_8c0bc138(0, 1, w, angle, -a, 51.25f);
            FUN_8c0bc138(1, 1, w, angle, a, 56.25f);
            FUN_8c0bc138(0, 0, w, angle, -a, 31.25f);
            FUN_8c0bc138(1, 0, w, angle, a, 36.25f);
            FUN_8c0bc138(0, 0, w, angle, -a, 41.25f);
            w->timer = w->timer + 1;
            if (w->timer == 3) {
                w->count = 0;
                w->state = w->state + 1;
            }
        }
        break;
    case 4:
        c = w->count;
        w->count = c + 1;
        if (c == 0x80) {
            w->count = 0;
            w->timer = 0;
            w->state = w->state + 1;
        }
        break;
    case 5:
        c = w->count;
        w->count = c + 1;
        if ((c & 0xF) == 0) {
            angle = -(w->core->angle + 0x800);
            if (w->timer >= 2) {
                y = (Float)(w->timer - 2) * 1.25f + 30.5f;
                FUN_8c0bbf74(0, w, angle, 0xA0, y);
                FUN_8c0bbf74(0, w, angle, -0xA0, y);
            }
            if (w->timer <= 2) {
                FUN_8c0bbf74(1, w, angle, 0xA0, 50.0f);
                FUN_8c0bbf74(1, w, angle, -0xA0, 50.0f);
            }
            w->timer = w->timer + 1;
            if (w->timer == 20) {
                w->timer = 0;
                w->count = 0;
                w->state = w->state + 1;
            }
        }
        break;
    }
}

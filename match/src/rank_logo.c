/* rank_logo.c: the ranking's logo (rank_logo.h): the light it is shown with (rank_light_init), its task's update (the
   angle, wrapped at a period, and the motion's frame), its draw (the model at the frame under the camera), and the make. */
#include "sdk.h"
#include "task.h"
#include "light.h"
#include "model.h"
#include "motion.h"
#include "rank_logo.h"

extern Uint8 DAT_8c174e40;                  /* 8C174E40: not 0 while the game is paused: the logo neither moves nor draws */
extern Sint32 DAT_8c11558c;                 /* 8C11558C: the angle's period (an unsigned number) */
extern Uint8 DAT_8c115288[];                /* 8C115288: the logo's object; its word at +0x1C (8C1152A4) is the flag 1 */
extern void FUN_8c058d14(void *obj, void *table, Float frame);   /* 8C058D14: the logo's camera at the frame (work +0; fr4, passed on to 8C058BDC) */

/* 8C0D1EBC: the ranking's light: angles 0xF380 and 0xC000, colours 1, intensity 1, ambient 0.5, multi colour 1, multi
   ambient 0.5 */
void rank_light_init(void)
{
    light.ax = 0xF380;
    light.ay = 0xC000;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.5f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.5f;
    light.ag = 0.5f;
    light.ab = 0.5f;
}

/* 8C0D1E4C: when not paused, the angle (work +0) goes up by 1 and wraps by the period, and the motion (work +4) steps
   by 1 frame, the motion's first flags 1 */
void rank_logo_update(void *work)
{
    Float *w = work;
    Float lim;

    if (DAT_8c174e40 == 0) {
        w[0] = w[0] + 1.0f;
        lim = (Float)DAT_8c11558c;
        if (lim < 0.0f) {
            lim = lim + 4294967296.0f;
        }
        if (lim < w[0]) {
            lim = (Float)DAT_8c11558c;
            if (lim < 0.0f) {
                lim = lim + 4294967296.0f;
            }
            w[0] = w[0] - lim;
        }
        motion_step(1, 0x20001, 0, &w[1], 1.0f);
    }
}

/* 8C0D1DBC: when not paused, the logo drawn under the camera: its object (0x20000) and its motion's model (0x20001) at
   the motion's frame (work +4), in the view matrix pushed and then set up by 8C058D14 */
void rank_logo_draw(void *work)
{
    Float *w = work;
    Float m[16];

    if (DAT_8c174e40 == 0) {
        njPushMatrixEx();
        njGetMatrix(&m);
        njUnitMatrix(0);
        FUN_8c058d14(DAT_8c115288, (void *)0x8C115588, w[0]);   /* 8C115588: the logo's table */
        njPostMultiMatrix(0, &m);
        model_draw(0, 0x20000);
        model_draw_motion(w[1], 0, 0x20001, 0);
        njPopMatrixEx();
    }
}

/* 8C0D1F20: the logo starts: the light, then its task (rank_logo_update, rank_logo_draw, work 8, list 0) with the angle
   and the frame 0, and the flag 1 set in the logo's object */
void rank_logo_make(void)
{
    Float *w;

    rank_light_init();
    w = task_create(rank_logo_update, rank_logo_draw, 8, 0);
    if (w != 0) {
        w[0] = 0.0f;
        w[1] = 0.0f;
    }
    *(Sint32 *)(DAT_8c115288 + 0x1C) = 1;
}

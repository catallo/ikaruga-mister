/* ramp.c: the ramp and the bar of models along it (ramp.h): their makes, updates and draws */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "script.h"
#include "ramp.h"

/* 8C0B5A90: the ramp's draw (task ramp_draw, list 0): its first model at -119 along Z, then six at -80 each */
void ramp_draw(void *work)
{
    Sint32 i;

    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, -119.0f);
    model_draw(0x40000000, 0xA0000);
    for (i = 0; i < 6; i++) {
        njTranslate(0, 0.0f, 0.0f, -80.0f);
        model_draw(0x40000000, 0xA0001);
    }
    njPopMatrixEx();
}

/* 8C0B5B20: the ramp's update (task ramp_update, list 0, no work): ends when the stage is past 500 */
void ramp_update(void *work)
{
    if (stage_state_q.pos > 500.0f) {
        task_end(work);
    }
}

/* 8C0B5B48: the bar's draw (task ramp_bar_draw, list 0, work 0x14): its place, then its models from its first
   (down by 160 for each before it) to its last, each 160 further down */
void ramp_bar_draw(void *work)
{
    RampBar *w = work;
    Uint8 i;

    njPushMatrixEx();
    njTranslateEx(&w->pos);
    njTranslate(0, 0.0f, 0.0f, (Float)(-160 * (Sint32)w->from));
    for (i = w->from; (Sint32)i < (Sint32)w->to; i++) {
        model_draw(0x40000000, 0xA0002);
        njTranslate(0, 0.0f, 0.0f, -160.0f);
    }
    njPopMatrixEx();
}

/* 8C0B5BE8: the bar's update (task ramp_bar_update, list 0, work 0x14). State 0 raises its speed by 0.001 a frame
   to 0.5, then state 1 waits until the stage is past 700 and sets its models to 4 to 7 (state 2). Its z scrolls by
   its speed, back by 160 when past 160 */
void ramp_bar_update(void *work)
{
    RampBar *w = work;

    if (w->state == 0) {
        if (0.5f > w->speed) {
            w->speed = w->speed + 0.001f;
        } else {
            w->state = w->state + 1;
        }
    } else if (w->state == 1) {
        if (stage_state_q.pos > 700.0f) {
            w->from = 4;
            w->to = 7;
            w->state = w->state + 1;
        }
    }
    w->pos.z = w->pos.z + w->speed;
    if (w->pos.z > 160.0f) {
        w->pos.z = w->pos.z - 160.0f;
    }
}

/* 8C0B5C70: makes the ramp (its update and draw, list 0) and its bar (ramp_bar_update, ramp_bar_draw, list 0,
   work 0x14): the bar at z -120, speed 0, state 0. */
void ramp_make(void)
{
    RampBar *w;

    task_create(ramp_update, ramp_draw, 0, 0);
    w = task_create(ramp_bar_update, ramp_bar_draw, 0x14, 0);
    if (w != 0) {
        w->state = 0;
        w->pos.x = 0.0f;
        w->pos.y = 0.0f;
        w->pos.z = -120.0f;
        w->speed = 0.0f;
        w->from = 0;
        w->to = 7;
    }
}

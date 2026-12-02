/* sweep_bar.c: the sweep bar: a task (list 0, work 0x88) whose two strips of vertices move across the screen (the
   sweep, 8 a frame, from 0 to 1040); past 320 its colour brightens a step a frame; its draw is FUN_8c09d524 */
#include "sdk.h"
#include "task.h"
#include "sweep_bar.h"

extern void FUN_8c09d524(void *work);                  /* 8C09D524: the bar's draw (not named) */

/* 8C09D588: the sweep bar's update: ends past 1040; else the sweep goes on 8, the colour brightens (after 320),
   and the strips are set: the right one always, the left one while the sweep is short of 640 */
void sweep_bar_update(void *work)
{
    SweepBar *s = work;
    Float x;
    Uint32 c;

    if (s->sweep > 1040.0f) {
        task_end(s);
        return;
    }
    s->sweep = s->sweep + 8.0f;
    if (s->sweep > 320.0f) {
        if (s->r < 200) {
            s->r = s->r + 1;
        }
        if (s->g < 200) {
            s->g = s->g + 1;
        }
        if (s->b < 200) {
            s->b = s->b + 1;
        }
    }
    c = (Uint32)s->r << 16 | (Uint32)s->g << 8 | s->b;
    x = 640.0f - s->sweep;
    s->strip_b[0].x = x + 400.0f;
    s->strip_b[0].y = 0.0f;
    s->strip_b[0].z = 0.02f;
    s->strip_b[0].colour = c;
    s->strip_b[1].x = x;
    s->strip_b[1].y = 0.0f;
    s->strip_b[1].z = 0.02f;
    s->strip_b[1].colour = c | 0xFF000000;
    s->strip_b[2].x = x + 400.0f;
    s->strip_b[2].y = 480.0f;
    s->strip_b[2].z = 0.02f;
    s->strip_b[2].colour = c;
    s->strip_b[3].x = x;
    s->strip_b[3].y = 480.0f;
    s->strip_b[3].z = 0.02f;
    s->strip_b[3].colour = c | 0xFF000000;
    if (s->sweep < 640.0f) {
        s->strip_a[0].x = x;
        s->strip_a[0].y = 0.0f;
        s->strip_a[0].z = 0.02f;
        s->strip_a[0].colour = c | 0xFF000000;
        s->strip_a[1].x = 0.0f;
        s->strip_a[1].y = 0.0f;
        s->strip_a[1].z = 0.02f;
        s->strip_a[1].colour = c | 0xFF000000;
        s->strip_a[2].x = x;
        s->strip_a[2].y = 480.0f;
        s->strip_a[2].z = 0.02f;
        s->strip_a[2].colour = c | 0xFF000000;
        s->strip_a[3].x = 0.0f;
        s->strip_a[3].y = 480.0f;
        s->strip_a[3].z = 0.02f;
        s->strip_a[3].colour = c | 0xFF000000;
    }
}

/* 8C09D860: makes a sweep bar (task sweep_bar_update, draw FUN_8c09d524, work 0x88, list 0) at sweep 0 with the
   colour 200, 145, 100 */
void sweep_bar_create(void)
{
    SweepBar *s;

    s = task_create(sweep_bar_update, FUN_8c09d524, 0x88, 0);
    if (s != 0) {
        s->sweep = 0.0f;
        s->r = 200;
        s->g = 145;
        s->b = 100;
    }
}

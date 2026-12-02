/* shot_spark.c: the sparks a shot throws at the field's edges, and the parts that bounce off the edges.
   edge_spark_make makes a part (part_b_make, extra 2) at a place with its flag; its step (edge_spark_step) slides it
   to the edge (11.5 or -11.5), holds it there 154 frames while it falls, then sends it off inward and ends it when
   the caller's flag is set. shot_edge_update (a task whose work is the piece) makes two of them when the piece has
   gone off the field, or ends when the piece is below -20. bounce_part_step is a part's step that bounces it off
   the field's sides at 22.5 and, when an area probe finds it, bursts it (kill_burst) with a sound. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "kill_burst.h"
#include "area.h"
#include "sound.h"
#include "shot_spark.h"

extern void *task_create(void (*update)(void *), void (*draw)(void *), long size, long list);

/* 8C0A7348: makes an edge spark: a part (part_b_make, extra 2) at (x, y) with the flag at 0x38 of its init struct;
   its speed is 0.25 toward the middle (from the sign of x) and -0.1 down, its step edge_spark_step */
void edge_spark_make(Float x, Float y, Uint8 flag)
{
    PartInit init;
    PartB *b;

    init.x = x;
    init.y = y;
    init.z = 0.0f;
    init.zero0c = 0;
    init.zero10 = 0;
    init.zero14 = 0;
    init.flag = flag;
    b = part_b_make((Sint32 *)&init, 2);
    if (b != 0) {
        b->step = edge_spark_step;
        if (x >= 0.0f) {
            b->p.vel.x = -0.25f;
        } else {
            b->p.vel.x = 0.25f;
        }
        b->p.vel.y = -0.1f;
        b->p.vel.z = 0.0f;
    }
}

/* 8C0A724C: an edge spark's step: it moves on at its velocity. State 0 holds it when it reaches the edge: at 11.5
   (from its side) it stops and falls at 0.25 (state 1 or 2), and the count of frames it has stayed (its extra word)
   counts up; at 154 it goes inward and the state becomes 3, which ends the part when its culled byte is set */
Sint32 edge_spark_step(void *work)
{
    Uint8 *p = work;
    Uint16 *count;
    Uint8 state;
    Float *x = (Float *)(p + 4);
    Float *y = (Float *)(p + 8);
    Float *vx = (Float *)(p + 0x10);
    Float *vy = (Float *)(p + 0x14);
    Uint8 moved;

    *x = *x + *vx;
    *y = *y + *vy;
    state = p[0x68];
    count = *(Uint16 **)(p + 0x78);
    if (state == 0) {
        moved = 0;
        if (*vx > 0.0f) {
            if (*x > -11.5f) {
                *x = -11.5f;
                moved = 1;
                p[0x68] = 1;
            }
        } else if (*x < 11.5f) {
            *x = 11.5f;
            moved = 1;
            p[0x68] = 2;
        }
        if (moved) {
            *count = 0;
            *vx = 0.0f;
            *vy = -0.25f;
        }
        return 0;
    }
    if (state == 1 || state == 2) {
        Uint16 n = *count;

        *count = n + 1;
        if (n == 154) {
            if (state == 1) {
                *vx = -0.25f;
            } else {
                *vx = 0.25f;
            }
            *vy = -0.1f;
            p[0x68] = 3;
        }
        return 0;
    }
    if (state == 3) {
        return p[0] != 0;
    }
    return 0;
}

/* 8C0A73CC: a piece's edge sparks (the work holds the piece, a 6DF8 task). When the piece's task has ended, two
   sparks at its height plus 11.5, at x 35 and 50 on the side the piece is on, and this task ends; while it is alive
   it ends when the piece is below -20 */
void shot_edge_update(void *work)
{
    Uint8 *piece = *(Uint8 **)work;
    Float y;

    if (((Task *)piece - 1)->dying == 0) {
        if (*(Float *)(piece + 8) < -20.0f) {
            task_end(work);
        }
    } else {
        Float a, b;

        if (*(Float *)(piece + 4) > 0.0f) {
            a = 35.0f;
            b = 50.0f;
        } else {
            a = -35.0f;
            b = -50.0f;
        }
        y = *(Float *)(piece + 8) + 11.5f;
        edge_spark_make(a, y, 1);
        edge_spark_make(b, y, 1);
        task_end(work);
    }
}

/* 8C0A7810: a bouncing part's step. It moves on at its velocity. State 0: at the field's sides (22.5) it stops
   its sideways speed, falls at 0.25 and goes to state 1. State 1: when the area probe finds it, its velocity is
   reversed, a burst (kill_burst, 1.75) and a sound (0x11B), and the step returns 1; else it returns 1 when its
   culled byte is set. Other states return 0 */
Sint32 bounce_part_step(void *work)
{
    Uint8 *p = work;
    Float *x = (Float *)(p + 4);
    Float *y = (Float *)(p + 8);
    Float *vx = (Float *)(p + 0x10);
    Float *vy = (Float *)(p + 0x14);

    *x = *x + *vx;
    *y = *y + *vy;
    if (p[0x68] == 0) {
        if (*vx <= 0.0f) {
            if (*x < 22.5f) {
                *x = 22.5f;
                *vx = 0.0f;
                *vy = -0.25f;
                p[0x68] = p[0x68] + 1;
            }
        } else if (-22.5f < *x) {
            *x = -22.5f;
            *vx = 0.0f;
            *vy = -0.25f;
            p[0x68] = p[0x68] + 1;
        }
    } else if (p[0x68] == 1) {
        if (area_probe((Float *)(p + 4)) != 0) {
            *vx = -*vx;
            *vy = -*vy;
            kill_burst(1.75f, 0xC2, (NJS_POINT3 *)(p + 4), (NJS_POINT3 *)vx, 0x3FFF);
            snd_shot_play((NJS_POINT3 *)(p + 4), 0x11B);
            return 1;
        }
        if (p[0] != 0) {
            return 1;
        }
    }
    return 0;
}

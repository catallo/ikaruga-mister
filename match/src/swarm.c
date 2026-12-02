/* swarm.c: stage 1's swarms: spawner tasks (list 3) that make parts (FUN_8c093ed4: its own task, with a step
   routine at +0x74 and extra data at +0x78) by a template. A swinging part's x is a centre plus a width times
   the sine of an angle that turns each step, and it falls by a speed until it is below the field's y 0; its
   other steps: a restarting swing (swarm_step_b) and a straight drift that ends after 60 steps (swarm_drift_step).
   swarm_spawn_update spawns pairs of swingers every 16 frames in four steps; swarm_rows_update makes rows of
   drifting parts (swarm_row_create) every 48 frames, till the stage place 6400. */
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "game.h"
#include "swarm.h"

extern Sint32 rand16(void);                         /* 8C079530 */
extern SwarmPart *FUN_8c093ed4(SwarmSrc *src, Uint32 extra);   /* 8C093ED4: a part from a template, with extra data */
extern SwarmSrc DAT_8c0e1958;                       /* 8C0E1958: the template the spawner starts from */
extern Sint32 __l_mods(Sint32 a, Sint32 b);         /* the compiler's modulus */

/* 8C098E7C: a swinging part's step: x from the swing's angle, y down by its speed; 1 (ends) once it is below 0
   and has its flag; else it turns toward its step's direction */
Sint32 swarm_step(SwarmPart *p)
{
    SwarmData *d;

    p->d[0] = p->pos[0];
    p->d[1] = p->pos[1];
    p->d[2] = p->pos[2];
    d = p->data;
    d->phase = d->phase + d->rate;
    p->pos[0] = d->amp * njSin(d->phase) + d->cx;
    p->pos[1] = p->pos[1] + d->vy;
    if (p->pos[1] < 0.0f && U8(p->flag) != 0) {
        return 1;
    }
    p->d[0] = p->pos[0] - p->d[0];
    p->d[1] = p->pos[1] - p->d[1];
    p->d[2] = p->pos[2] - p->d[2];
    p->angle = (Sint32)(-p->d[0] * 4096.0f + 32768.0f);
    return 0;
}

/* 8C098F4C: a swinging part from a template: its step, its swing (centre, width, speed from p; angle and rate from
   the template's bytes shifted up 8), placed at the first step's x */
void swarm_init(SwarmPart *p, SwarmSrc *src)
{
    SwarmData *d;

    p->d[2] = 0.0f;
    p->d[1] = 0.0f;
    p->d[0] = 0.0f;
    p->step = swarm_step;
    d = p->data;
    d->cx = src->p[0];
    d->amp = src->p[1];
    d->vy = src->p[2];
    d->phase = U8(src->phase) << 8;
    d->rate = U8(src->rate) << 8;
    p->pos[0] = d->amp * njSin(d->phase) + d->cx;
    p->pos[1] = p->pos[1] + d->vy;
}

/* 8C098FE0: a swinging part (0x18 bytes of data) from the template; 0 when there was no memory */
SwarmPart *swarm_make(SwarmSrc *src)
{
    SwarmPart *p;

    p = FUN_8c093ed4(src, 0x18);
    if (p != 0) {
        swarm_init(p, src);
    }
    return p;
}

/* 8C099010: the swarm spawner's update: 46 frames of waiting, then every 16 frames one of four steps, each making
   two swingers on the template's two phases (0x38 and 0xB8): step 0 picks a random side, 1 a random one for each
   (the second the other), 2 the opposite of step 0's; 3 makes none and ends the task once the stage is past 2150 */
void swarm_spawn_update(void *work)
{
    SwarmSpawn *s = work;
    Uint8 side;

    switch (s->state) {
    case 0:
        if (s->timer++ == 45) {
            s->timer = 0;
            s->state++;
        }
        break;
    case 1:
        if ((s->timer++ & 15) != 0) {
            break;
        }
        switch (s->step) {
        case 0:
            s->side = rand16() & 1;
            s->src.flag = s->side;
            s->src.phase = 0x38;
            swarm_make(&s->src);
            s->src.phase = 0xB8;
            swarm_make(&s->src);
            break;
        case 1:
            side = rand16() & 1;
            s->src.flag = side;
            s->src.phase = 0x38;
            swarm_make(&s->src);
            s->src.flag = side ^ 1;
            s->src.phase = 0xB8;
            swarm_make(&s->src);
            break;
        case 2:
            s->src.flag = s->side ^ 1;
            s->src.phase = 0x38;
            swarm_make(&s->src);
            s->src.phase = 0xB8;
            swarm_make(&s->src);
            break;
        case 3:
            if (stage_state_q.pos > 2150.0f) {
                task_end(s);
                return;
            }
            break;
        }
        s->step++;
        if (s->step > 3) {
            s->step = 0;
        }
        break;
    }
}

/* 8C09915C: makes the swarm spawner (task swarm_spawn_update, list 3, work 0x48), its template copied from
   DAT_8c0e1958 */
SwarmSpawn *swarm_spawn_create(void)
{
    SwarmSpawn *s;

    s = task_create(swarm_spawn_update, 0, 0x48, 3);
    if (s != 0) {
        s->state = 0;
        s->timer = 0;
        s->step = 0;
        s->src = DAT_8c0e1958;
    }
    return s;
}

/* 8C0991D4: swarm_step with a second angle: it too goes up by the rate each step, and past 0x7FFF it is cleared and
   the swing's angle is cut to its high byte */
Sint32 swarm_step_b(SwarmPart *p)
{
    SwarmData *d;

    p->d[0] = p->pos[0];
    p->d[1] = p->pos[1];
    p->d[2] = p->pos[2];
    d = p->data;
    d->phase = d->phase + d->rate;
    d->phase2 = d->phase2 + d->rate;
    if (d->phase2 > 0x7FFF) {
        d->phase2 = 0;
        d->phase = d->phase & 0xFF00;
    }
    p->pos[0] = d->amp * njSin(d->phase) + d->cx;
    p->pos[1] = p->pos[1] + d->vy;
    if (p->pos[1] < 0.0f && U8(p->flag) != 0) {
        return 1;
    }
    p->d[0] = p->pos[0] - p->d[0];
    p->d[1] = p->pos[1] - p->d[1];
    p->d[2] = p->pos[2] - p->d[2];
    p->angle = (Sint32)(-p->d[0] * 4096.0f + 32768.0f);
    return 0;
}

/* 8C0992C8: swarm_init for swarm_step_b (its second angle 0) */
void swarm_init_b(SwarmPart *p, SwarmSrc *src)
{
    SwarmData *d;

    p->d[2] = 0.0f;
    p->d[1] = 0.0f;
    p->d[0] = 0.0f;
    p->step = swarm_step_b;
    d = p->data;
    d->cx = src->p[0];
    d->amp = src->p[1];
    d->vy = src->p[2];
    d->phase = U8(src->phase) << 8;
    d->phase2 = 0;
    d->rate = U8(src->rate) << 8;
    p->pos[0] = d->amp * njSin(d->phase) + d->cx;
    p->pos[1] = p->pos[1] + d->vy;
}

/* 8C099360: swarm_make for swarm_step_b */
SwarmPart *swarm_make_b(SwarmSrc *src)
{
    SwarmPart *p;

    p = FUN_8c093ed4(src, 0x18);
    if (p != 0) {
        swarm_init_b(p, src);
    }
    return p;
}

/* 8C099390: a drifting part's step: its counter (the data's halfword) goes up; past 60 it ends when it has its
   flag; else it moves by its step's speed */
Sint32 swarm_drift_step(SwarmPart *p)
{
    Uint16 *count = p->data;
    Uint16 c = *count;

    *count = c + 1;
    if (c > 60 && U8(p->flag) != 0) {
        return 1;
    }
    p->pos[0] = p->pos[0] + p->d[0];
    p->pos[1] = p->pos[1] + p->d[1];
    p->pos[2] = p->pos[2] + p->d[2];
    return 0;
}

/* 8C0993E4: a drifting part from a template: its step, its speed from the template's p, its counter 0 */
static void swarm_init_drift(SwarmPart *p, SwarmSrc *src)
{
    p->step = swarm_drift_step;
    p->d[0] = src->p[0];
    p->d[1] = src->p[1];
    p->d[2] = src->p[2];
    *(Uint16 *)p->data = 0;
}

/* 8C09941C: a drifting part (2 bytes of data) from the template; 0 when there was no memory */
SwarmPart *swarm_make_drift(SwarmSrc *src)
{
    SwarmPart *p;

    p = FUN_8c093ed4(src, 2);
    if (p != 0) {
        swarm_init_drift(p, src);
    }
    return p;
}

/* 8C099448: a row's update: ends below y -40; every 48 frames makes a drifting part at its y (the flag flips
   after 3 of them); its y goes on by its speed */
void swarm_row_update(void *work)
{
    SwarmRow *r = work;

    if (r->y < -40.0f) {
        task_end(r);
    } else {
        if (r->timer == 0) {
            r->src.pos[1] = r->y;
            swarm_make_drift(&r->src);
            r->count++;
            if (U8(r->count) == 3) {
                r->src.flag = r->src.flag ^ 1;
                r->count = 0;
            }
            r->timer = 48;
        } else {
            r->timer--;
        }
        r->y = r->y + r->dy;
    }
}

/* 8C0994DC: makes a row's task (swarm_row_update, list 3, work 0x4C) at y with speed dy, the side (0: x -32, drifting at
   -0.2; else x 32, at 0.2): 8 drifting parts across it at 48 apart, their flags by n mod 6 (set for the three
   after the middle) */
void swarm_row_create(Float y, Float dy, Uint8 side, Sint8 n)
{
    SwarmRow *r;
    Sint8 m, c;
    Uint8 i;

    r = task_create(swarm_row_update, 0, 0x4C, 3);
    if (r != 0) {
        r->timer = 48;
        r->y = y;
        r->dy = dy;
        r->src.pos[0] = (Float)(side == 0 ? -32 : 32);
        r->src.pos[1] = y;
        r->src.pos[2] = 0.0f;
        r->src.unk_0c = 0;
        r->src.angle = 0x8000;
        r->src.unk_14 = 0;
        r->src.p[0] = side == 0 ? 0.2f : -0.2f;
        r->src.p[1] = dy;
        r->src.p[2] = 0.0f;
        m = __l_mods(n, 6);
        c = m;
        if (m > 0) {
            c = 6 - m;
        }
        for (i = 0; i < 8; i++) {
            r->src.flag = c > 2;
            swarm_make_drift(&r->src);
            c++;
            if (c == 6) {
                c = 0;
            }
            r->src.pos[0] = r->src.p[0] * 48.0f + r->src.pos[0];
        }
        r->src.flag = m < 3;
        r->count = __l_mods(m, 3);
        r->src.pos[0] = (Float)(side == 0 ? -32 : 32);
    }
}

/* 8C099610: the rows' spawner's update: ends past the stage place 6400; waits 31 frames, then every 49 makes a row
   at 45 going at -0.2 (swarm_row_create) on the side that flips each time */
void swarm_rows_update(void *work)
{
    SwarmRows *s = work;
    Uint16 t;

    if (stage_state_q.pos > 6400.0f) {
        task_end(s);
    } else {
        switch (s->state) {
        case 0:
            if (s->timer++ == 30) {
                s->timer = 0;
                s->state++;
            }
            break;
        case 1:
            t = s->timer + 1;
            s->timer = t;
            if (t == 48) {
                if ((s->step & 1) == 0) {
                    swarm_row_create(45.0f, -0.2f, s->side, s->step);
                    s->side = s->side ^ 1;
                } else if ((s->step & 1) == 1) {
                    swarm_row_create(45.0f, -0.2f, s->side, s->step);
                    s->side = s->side ^ 1;
                }
                s->step++;
                s->timer = 0;
            }
            break;
        }
    }
}

/* 8C0996D0: makes the rows' spawner (task swarm_rows_update, list 3, work 0x48) */
SwarmRows *swarm_rows_create(void)
{
    SwarmRows *s;

    s = task_create(swarm_rows_update, 0, 0x48, 3);
    if (s != 0) {
        s->state = 0;
        s->timer = 0;
        s->step = 0;
        s->side = 0;
    }
    return s;
}

/* bar.c: a bar, a line across the field of five slots (bar.h). Each frame bar_update sets its points; in its burst
   states it spawns five parts (bar_part_make) in turn, two going up and three down, which run along their slot's
   points (bar_part_update): a part that meets a point of the bar, or an area, bursts and ends. The bar ends after its
   bursts (state 2 once its timer passes 400) or when the parts' owner has ended. */
#include "sdk.h"
#include "task.h"
#include "area.h"
#include "kill_burst.h"
#include "sound.h"
#include "part.h"
#include "bar.h"

extern void FUN_8c0b2248(void *work);           /* 8C0B2248: the bar's draw, an rts (not named) */

#define BAR_SETTING (*(Uint8 *)0x8C174E18)   /* DAT_8c174e18: the stage setting (0: the burst comes every 0x30 frames) */

/* 8C0B224C: the bar's update (task work Bar). State 0 sets the points to 50 and -50 and goes to 1; state 1 counts its
   bursts: each time its wait runs out it spawns the five parts (and flips its side), and after 0x340 frames it goes to
   2; state 2 ends the task after 400 frames. Each frame the points move to last frame's edges (top less 2.5, bottom
   plus 2.5) and back to 50 and -50; its time goes up by 1 */
void bar_update(void *work)
{
    Bar *b = work;
    BarSpec s;
    Sint32 i;
    Uint8 f;

    if (b->state == 0) {
        b->time = 0;
        for (i = 0; i < 5; i++) {
            b->top[i] = 50.0f;
            b->bot[i] = -50.0f;
        }
        b->state = 1;
    } else if (b->state == 2 && b->time > 400) {
        task_end(work);
        return;
    }
    if (b->state == 1) {
        if (b->time < 0x340) {
            if (b->wait == 0) {
                f = b->flip & 1;
                s.pos[0] = 0.0f;
                s.pos[1] = f ? 42.5f : -42.5f;
                s.pos[2] = 0.0f;
                s.unk_0c = 0.0f;
                s.unk_10 = f ? 0x8000 : 0;
                s.unk_14 = 0.0f;
                s.vy = f ? -0.25f : 0.25f;
                s.side = (f == 0);
                s.slot = 2;
                bar_part_make(&s, b);
                s.pos[0] = 9.5f;
                s.slot = 4;
                bar_part_make(&s, b);
                s.pos[0] = -9.5f;
                s.slot = 0;
                bar_part_make(&s, b);
                s.pos[1] = f ? -42.5f : 42.5f;
                s.unk_10 = f ? 0 : 0x8000;
                s.vy = f ? 0.25f : -0.25f;
                s.side = f;
                s.pos[0] = 4.75f;
                s.slot = 3;
                bar_part_make(&s, b);
                s.pos[0] = -4.75f;
                s.slot = 1;
                bar_part_make(&s, b);
                b->flip = b->flip + 1;
                b->wait = (BAR_SETTING == 0) ? 0x30 : 0x1f;
            } else {
                b->wait = b->wait - 1;
            }
        } else {
            b->time = 0;
            b->state = 2;
        }
    }
    for (i = 0; i < 5; i++) {
        b->top_ext[i] = b->top[i] - 2.5f;
        b->bot_ext[i] = b->bot[i] + 2.5f;
        b->top[i] = 50.0f;
        b->bot[i] = -50.0f;
    }
    b->time = b->time + 1;
}

/* 8C0B21EC: makes a part of a bar (family C, 8 bytes of room) from the spec: its speed across is 0, its speed up the
   spec's, its step bar_part_update; its room holds the slot and the bar. Returns the part, or 0 */
PartC *bar_part_make(BarSpec *s, Bar *bar)
{
    PartC *c = part_c_make((Sint32 *)s, 8);

    if (c != 0) {
        BarPartExtra *x;

        c->p.vel.x = 0.0f;
        c->p.vel.y = s->vy;
        c->p.vel.z = 0.0f;
        c->step = bar_part_update;
        x = c->extra;
        x->slot = s->slot;
        x->unk_02 = 0;
        x->bar = bar;
    }
    return c;
}

/* 8C0B208C: a bar part's step: it ends when its bar has ended. Its state (unk_68) starts when it is on the side it
   goes to; it moves by its velocity; it is tested against the areas, and against its slot's points (going up: its
   top edge; going down: its bottom); at a hit it turns its speed about, bursts (kill_burst, a sound) and ends.
   Returns 1 to end, 0 to go on */
Sint32 bar_part_update(void *work)
{
    PartC *p = work;
    BarPartExtra *x = p->extra;
    Bar *bar = x->bar;
    Sint32 k = x->slot;
    Sint32 hit = 0;

    if (((Task *)bar - 1)->dying != 0) {
        return 1;
    }
    if (p->unk_68 == 0) {
        if (p->p.vel.y <= 0.0f) {
            if (p->p.pos.y < 0.0f) {
                p->unk_68 = 1;
            }
        } else if (p->p.pos.y > 0.0f) {
            p->unk_68 = 1;
        }
    } else if (p->unk_68 == 1 && p->p.culled != 0) {
        return 1;
    }
    p->p.pos.x = p->p.pos.x + p->p.vel.x;
    p->p.pos.y = p->p.pos.y + p->p.vel.y;
    if (area_probe((Float *)&p->p.pos) != 0) {
        hit = 1;
    } else if (p->p.vel.y > 0.0f) {
        if (p->p.pos.y <= bar->top_ext[k]) {
            if (bar->bot[k] < p->p.pos.y) {
                bar->bot[k] = p->p.pos.y;
            }
        } else {
            hit = 1;
        }
    } else {
        if (bar->bot_ext[k] <= p->p.pos.y) {
            if (p->p.pos.y < bar->top[k]) {
                bar->top[k] = p->p.pos.y;
            }
        } else {
            hit = 1;
        }
    }
    if (hit) {
        p->p.vel.y = -p->p.vel.y;
        kill_burst(1.25f, 0x41, &p->p.pos, &p->p.vel, 0x3FFF);
        snd_shot_play(&p->p.pos, 0x102);
        return 1;
    }
    return 0;
}

/* 8C0B2558: a timed sequence's routine (the record at 8C0F1504, due at 2080 with the next record's flag 0x81): makes a
   bar (task bar_update, draw FUN_8c0b2248, work 0x58, list 3): state 0, wait 0, flip 0. Its return is not used by the
   sequence (the game leaves 81 or 0 in r0) */
void bar_make(void)
{
    Bar *b = task_create(bar_update, FUN_8c0b2248, 0x58, 3);

    if (b != 0) {
        b->state = 0;
        b->wait = 0;
        b->flip = 0;
    }
}

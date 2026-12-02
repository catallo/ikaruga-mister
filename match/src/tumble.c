/* tumble.c: the tumbling parts (tumble.h). A tumble task waits 300 frames, then makes a pair of parts every 6 frames (its
   pairs' side picked from its bit by its frame counter), 18 pairs; each part (family C) waits its count, turns half a turn
   in 8 frames while it drifts sideways, then is set to one side and falls, and turns back and forth. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "tumble.h"

extern Uint32 rand16(void);                 /* 8C079530: the low 16 bits of the random seed's next value */

/* 8C0C00A8: a tumbling part's step. Under 30 and culled it ends (returns 1). Its state: 0 waits its count, then its speed y
   is 0 (state 1); 1 turns its angle 0x800 a frame (minus when its side is set) for 8 frames, then its speed x is its drift
   (minus when its side is set) (state 2); 2 waits its count, then its place x is 3.5 (minus when its side is set) and its
   speed x 0 (state 3); 3 turns back for 8 frames, then its speed y is its fall and its side flips (state 0). Then it moves
   by its speed */
Sint32 tumble_part_step(void *work)
{
    PartC *p = work;
    TumbleExtra *e = p->extra;

    if (30.0f > p->p.pos.y && p->p.culled != 0) {
        return 1;
    }
    if (p->unk_68 == 0) {
        e->counter = e->counter + 1;
        if (e->counter == e->count) {
            e->counter = 0;
            p->p.vel.y = 0.0f;
            p->unk_68 = p->unk_68 + 1;
        }
    } else if (p->unk_68 == 1) {
        if (e->side != 0) {
            p->p.rot_y = p->p.rot_y - 0x800;
        } else {
            p->p.rot_y = p->p.rot_y + 0x800;
        }
        e->counter = e->counter + 1;
        if (e->counter == 8) {
            e->counter = 0;
            if (e->side != 0) {
                p->p.vel.x = -e->drift;
            } else {
                p->p.vel.x = e->drift;
            }
            p->unk_68 = p->unk_68 + 1;
        }
    } else if (p->unk_68 == 2) {
        e->counter = e->counter + 1;
        if (e->counter == e->count) {
            e->counter = 0;
            if (e->side != 0) {
                p->p.pos.x = -3.5f;
            } else {
                p->p.pos.x = 3.5f;
            }
            p->p.vel.x = 0.0f;
            p->unk_68 = p->unk_68 + 1;
        }
    } else if (p->unk_68 == 3) {
        if (e->side == 0) {
            p->p.rot_y = p->p.rot_y - 0x800;
        } else {
            p->p.rot_y = p->p.rot_y + 0x800;
        }
        e->counter = e->counter + 1;
        if (e->counter == 8) {
            e->counter = 0;
            p->p.vel.y = e->fall;
            e->side = e->side ^ 1;
            p->unk_68 = 0;
        }
    }
    p->p.pos.x = p->p.pos.x + p->p.vel.x;
    p->p.pos.y = p->p.pos.y + p->p.vel.y;
    return 0;
}

/* 8C0C022C: makes a tumbling part (part_c_make, room 0x10) from its record (the task's spec at +4): its step
   tumble_part_step, speed x 0 and z 0, its extra: side (the record's +0x39), count (+0x3A), counter 0, drift 8 over the count,
   fall -7 over the count; its speed y is the fall. Returns it or 0 */
PartC *tumble_part_make(Uint8 *rec)
{
    PartC *p;
    TumbleExtra *e;

    p = part_c_make((Sint32 *)rec, 0x10);
    if (p != 0) {
        p->step = tumble_part_step;
        p->p.vel.x = 0.0f;
        p->p.vel.z = 0.0f;
        e = p->extra;
        e->side = rec[0x39];
        e->count = rec[0x3A];
        e->counter = 0;
        e->drift = 8.0f / (Float)e->count;
        e->fall = -7.0f / (Float)e->count;
        p->p.vel.y = e->fall;
    }
    return p;
}

/* 8C0C02B4: the tumble task's update. State 0 counts its timer up and goes to state 1 when it is past 300. State 1: when its
   timer is 0, it makes a pair of parts at x - 3.5 and x + 3.5 (tumble_part_make from its record, the side bits by its frame
   counter mod 6: 0 keeps its bit, 2 is a random bit and its inverse, 4 the inverse of its bit, then a random bit is kept),
   then its frame counter goes up by 2 (at 0x24 the task ends) and its count comes down by 1 when the frame is even and the
   count is over 10; its timer is 21 + 3 times the count. Else its timer goes down */
void tumble_task_update(void *work)
{
    TumbleTask *t = work;
    Float x;
    Uint8 a;
    Uint8 b;

    if (t->state == 0) {
        t->timer = t->timer + 1;
        if (t->timer > 300) {
            t->timer = 0;
            t->state = t->state + 1;
        }
    } else if (t->state == 1) {
        if (t->timer == 0) {
            x = t->x;
            if (t->frame % 6 == 0) {
                a = t->bit;
                b = a;
            } else if (t->frame % 6 == 2) {
                a = rand16() & 1;
                b = a ^ 1;
            } else {
                a = t->bit ^ 1;
                b = a;
                t->bit = rand16() & 1;
            }
            t->x = x - 3.5f;
            t->part_bit = a;
            t->part_side = 0;
            t->part_count = t->count;
            tumble_part_make((Uint8 *)&t->x);
            t->x = x + 3.5f;
            t->part_bit = b;
            t->part_side = 1;
            t->part_count = t->count;
            tumble_part_make((Uint8 *)&t->x);
            t->x = x;
            t->frame = t->frame + 2;
            if (t->frame == 0x24) {
                task_end(t);
            } else {
                if (t->frame % 2 == 0 && t->count > 10) {
                    t->count = t->count - 1;
                }
                t->timer = t->count * 3 + 0x15;
            }
        } else {
            t->timer = t->timer - 1;
        }
    }
}

/* 8C0C0414: makes a tumble task (tumble_task_update, list 3, work 0x48): its work a copy of the spec's 0x40 bytes at +4, its
   state 0, timer 0, frame 0, count 0x14 and its bit random (rand16 and 1). Returns 0 */
Sint32 tumble_task_make(Uint8 *spec)
{
    TumbleTask *t;
    Uint32 *d;
    Uint32 *s;
    Sint32 i;

    t = task_create(tumble_task_update, 0, 0x48, 3);
    if (t != 0) {
        d = (Uint32 *)((Uint8 *)t + 4);
        s = (Uint32 *)spec;
        for (i = 0; i < 16; i++) {
            d[i] = s[i];
        }
        t->state = 0;
        t->count = 0x14;
        t->bit = rand16() & 1;
        t->timer = 0;
        t->frame = 0;
    }
    return 0;
}

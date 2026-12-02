/* spread.c: the spread's pieces (spread.h): a family C part made from a record, spawned from a record at its angle,
   and the emitter that makes pieces in turn around a circle (its base angle down by 0x1200 a piece) */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "part.h"
#include "spread.h"

extern Uint8 DAT_8c174e18;                     /* 8C174E18: the difficulty (0 normal, 1 and 2 hard) */
extern void FUN_8c0c04a0(void *work);          /* 8C0C04A0: a piece's step (outside this file, not named yet) */

/* 8C0C05D8: a piece (part_c_make from the record, extra 8): its step FUN_8c0c04a0, its speed from the record's, its
   extra's short 0; returns the piece, or 0 when no task was made */
PartC *spread_piece_make(SpreadRec *src)
{
    PartC *p = part_c_make((Sint32 *)src, 8);

    if (p != 0) {
        p->step = (Sint32 (*)(void *))FUN_8c0c04a0;
        p->p.vel.x = src->vx;
        p->p.vel.y = src->vy;
        p->p.vel.z = 0.0f;
        *(Sint16 *)p->extra = 0;
    }
    return p;
}

/* 8C0C0628: a piece at the record's angle: its place is the polar of 50 at the angle (the record's own place), its speed
   the polar of -1, its y times 1.125; then the piece is made. Nothing when the setting is 0 and the record's flag is set */
PartC *spread_piece_spawn(SpreadRec *r)
{
    if (DAT_8c174e18 == 0 && r->flag != 0) {
        return 0;
    }
    polar_point(50.0f, r->ang - 0x8000, (NJS_POINT3 *)r);
    polar_point(-1.0f, r->ang - 0x8000, (NJS_POINT3 *)&r->vx);
    r->y = r->y * 1.125f;
    return spread_piece_make(r);
}

/* 8C0C06A8: the emitter's update: its counter waits 200 frames (state 0), then (state 1) each time it runs out a piece is
   made at the base angle (its place from the polar of 50, its speed of -1, its side by index mod 6) and the base goes down
   by 0x1200; the counter is then 24 (every third piece) or 8. The task ends after the 63rd piece */
void spread_emit_update(void *work)
{
    SpreadEmit *e = work;
    NJS_POINT3 out1, out2;
    Uint16 c;

    if (e->state == 0) {
        e->counter = e->counter + 1;
        if (e->counter > 200) {
            e->counter = 0;
            e->state = e->state + 1;
        }
    } else if (e->state == 1) {
        c = e->counter;
        e->counter = c - 1;
        if (c == 0) {
            polar_point(50.0f, e->base, &out1);
            polar_point(-1.0f, e->base, &out2);
            e->rec.x = out1.x;
            e->rec.y = out1.y * 1.125f;
            e->rec.ang = e->base + 0x8000;
            e->rec.vx = out2.x;
            e->rec.vy = out2.y;
            e->rec.side = (Uint8)((e->index % 6) >= 3);
            spread_piece_make(&e->rec);
            e->index = e->index + 1;
            e->base = e->base - 0x1200;
            if (e->index % 3 == 0) {
                e->counter = 24;
            } else {
                e->counter = 8;
            }
            if (e->index == 63) {
                task_end(work);
            }
        }
    }
}

/* 8C0C07F8: makes an emitter (task spread_emit_update, list 3, work 0x4C): its state 0, its record copied from the spec,
   its counter and index 0 and its base 0x2800; returns 0 (the task's work is not given back) */
Sint32 spread_emit_make(SpreadRec *spec)
{
    SpreadEmit *e = task_create(spread_emit_update, 0, 0x4C, 3);

    if (e != 0) {
        e->state = 0;
        e->rec = *spec;
        e->counter = 0;
        e->index = 0;
        e->base = 0x2800;
    }
    return 0;
}

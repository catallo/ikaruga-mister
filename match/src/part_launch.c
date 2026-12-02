/* part_launch.c: parts made from a stage record (part_launch.h): a family C part flying off at the record's speed and
   heading, a family B part falling then drifting sideways (its step is here too), and a family B part spinning
   (its step, 8C0A8064, is not in this file). Each is a part (part.c) with a 'step' that the part's update calls. */
#include "sdk.h"
#include "part.h"
#include "task.h"
#include "polar_vel.h"
#include "ship_part.h"
#include "part_launch.h"
#include "game.h"

extern Sint32 part_c_flight_step(void *work);     /* 8C0A8404: the flying part's step (another file) */
extern Sint32 FUN_8c0a8064(void *work);     /* 8C0A8064: the spinning part's step (another file) */
extern Float stage_pos;                     /* 8C1E7D64: the stage's position */

/* 8C0A8244: a ship burst task (work 0x4C, list 3; the maker is elsewhere). Until the stage's position is past 10100
   it counts its interval (20 frames); then it makes two parts at the ship (ship_part_make, its record and its work as
   the owner): the first at x 35 (-35 for side 1) and y 27.5, the team flag, 16 frames; the second at x -20 (20 for side
   1) and y 42.5, the other team, 72 frames, its y angle 0x8000. Then the side flips and the pair count goes up; after two
   pairs the count and the team flag are reset and flipped instead */
void ship_burst_update(void *work)
{
    ShipBurst *w = work;
    Uint16 c;

    if (stage_pos > 10100.0f) {
        task_end(w);
        return;
    }
    c = w->counter;
    w->counter = c + 1;
    if (c == w->interval) {
        w->counter = 0;
        if (w->bursts < 2) {
            w->rec.x = (Float)(U8(w->side) == 0 ? 35 : -35);
            w->rec.y = 27.5f;
            w->rec.rot[1] = U8(w->side) == 0 ? 0x4000 : 0xFFFFC000;
            w->rec.rot[2] = U8(w->side) == 0 ? 0xFFFE0000 : 0x20000;
            w->rec.team = w->flag;
            w->rec.frames = 0x10;
            ship_part_make((Uint8 *)&w->rec, w);
            w->rec.x = (Float)(U8(w->side) == 0 ? -20 : 20);
            w->rec.y = 42.5f;
            w->rec.rot[1] = 0x8000;
            w->rec.rot[2] = U8(w->side) == 0 ? 0xFFFE0000 : 0x20000;
            w->rec.team = w->flag ^ 1;
            w->rec.frames = 0x48;
            ship_part_make((Uint8 *)&w->rec, w);
            w->side = w->side ^ 1;
            w->bursts = w->bursts + 1;
        } else {
            w->bursts = 0;
            w->flag = w->flag ^ 1;
        }
    }
}

/* 8C0A8390: a stage event's routine (record 24 of the stage 2 table at 8C0E8B00, due at 5200): makes a ship burst
   (ship_burst_update, list 3, work 0x4C): side 0, team 0, interval 20, the counts 0, and its record's place (0, 27.5, 0),
   rot 0, the floats 0, -0.5 and 0, team 0. Returns it, or 0 when there is no room */
ShipBurst *ship_burst_make(void)
{
    ShipBurst *w = task_create(ship_burst_update, 0, 0x4C, 3);

    if (w != 0) {
        w->side = 0;
        w->flag = 0;
        w->interval = 20;
        w->counter = 0;
        w->bursts = 0;
        w->rec.x = 0.0f;
        w->rec.y = 27.5f;
        w->rec.z = 0.0f;
        w->rec.rot[0] = 0;
        w->rec.rot[1] = 0;
        w->rec.rot[2] = 0;
        w->rec.unk_18 = 0.0f;
        w->rec.unk_1c = -0.5f;
        w->rec.unk_20 = 0.0f;
        w->rec.team = 0;
    }
    return w;
}

/* 8C0A8518: makes a family C part from the record src (its kind at +0x39, its speed at +0x18, the float at +0x1C):
   its step is 8C0A8404; its extra room holds the kind, a timer of 0 and the two floats; it is set flying at its
   speed along its heading. Returns the part, 0 when no task was made */
PartC *part_c_flight_make(Uint8 *src)
{
    PartC *c = part_c_make((Sint32 *)src, 12);
    FlyExtra *x;

    if (c != 0) {
        c->step = part_c_flight_step;
        x = c->extra;
        x->timer = 0;
        x->kind = src[0x39];
        x->speed = *(Float *)(src + 0x18);
        x->a1c = *(Float *)(src + 0x1C);
        part_vel_polar(&c->p, x->speed);
    }
    return c;
}

/* 8C0A8578: a falling part's step (part_b_fall_make): its state at +0x68: 0 waits until its timer is past 120, then
   1 slows its fall (speed y x 0.95) until its timer is past 360, then 2 drifts sideways (x by 0.0125 a frame, the
   sign by its kind: kind 0 to the left). Then its place moves by its speed and its timer goes on. Returns 0 */
Sint32 part_b_fall_step(void *work)
{
    PartB *b = work;
    FallExtra *x = b->extra;

    if (U8(b->unk_68) == 0) {
        if (x->timer > 120) {
            x->timer = 0;
            b->unk_68 = b->unk_68 + 1;
        }
    } else if (U8(b->unk_68) == 1) {
        b->p.vel.y = b->p.vel.y * 0.95f;
        if (x->timer > 360) {
            b->unk_68 = 2;
        }
    } else if (U8(b->unk_68) == 2) {
        if (U8(x->kind) == 0) {
            b->p.vel.x = b->p.vel.x - 0.0125f;
        } else {
            b->p.vel.x = b->p.vel.x + 0.0125f;
        }
    }
    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    x->timer = x->timer + 1;
    return 0;
}

/* 8C0A8628: makes a family B part from the record src (its kind at +0x39): falling, its speed y the record's +0x18
   negated, x and z 0, its step part_b_fall_step; its extra room holds the kind and a timer of 0. Nothing when no task
   was made */
void part_b_fall_make(Uint8 *src)
{
    PartB *b = part_b_make((Sint32 *)src, 6);
    FallExtra *x;

    if (b != 0) {
        b->step = part_b_fall_step;
        b->p.vel.x = 0.0f;
        b->p.vel.y = -*(Float *)(src + 0x18);
        b->p.vel.z = 0.0f;
        x = b->extra;
        x->timer = 0;
        x->kind = src[0x39];
    }
}

/* 8C0A81EC: makes a family B part that spins (step 8C0A8064), its extra room zeroed except its radius (0.75),
   set flying at that speed along its heading. Returns the part, 0 when no task was made */
PartB *part_b_spin_make(Uint8 *src)
{
    PartB *b = part_b_make((Sint32 *)src, 36);
    SpinExtra *x;

    if (b != 0) {
        b->step = FUN_8c0a8064;
        x = b->extra;
        x->kind = 0;
        x->angle = 0;
        x->r = 0.75f;
        x->counter = 0;
        x->power = 0;
        x->unk_20 = 0;
        part_vel_polar(&b->p, x->r);
    }
    return b;
}

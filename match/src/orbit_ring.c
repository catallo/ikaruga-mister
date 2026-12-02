/* orbit_ring.c: the orbiting ring: a task on list 4 (work 0x40) that goes from its start to its end, and twelve
   spokes (objects from FUN_8c09419c) that turn round it at their angles. */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "script.h"
#include "orbit_ring.h"

extern Sint32 rand16(void);                            /* 8C079530 */
extern OrbitPart *FUN_8c09419c(void *init, Uint32 size);  /* 8C09419C: makes a spoke object (not named) */

/* 8C0969BC: the ring's update, by its state: 0 turns in (from the start, round to the middle), 1 goes to the end
   on its turn, 2 waits, 3 climbs (after stage position 3800) and ends above 40, 4 drops (after 3500, a ring that
   does not turn) and ends below 90; the phase goes on by its speed */
void orbit_ring_update(void *work)
{
    OrbitRing *o = work;
    Float f, g;
    Uint16 t16;

    switch (o->state) {
    case 0:
        o->turn = o->turn + 0x140;
        if (o->turn < 0x8000) {
            o->pos.x = o->start.x * (njCos(o->turn) + 1.0f) * 0.5f;
        } else {
            o->turn = 0;
            o->pos.x = 0.0f;
            o->state = o->state + 1;
            o->start.x = 0.0f;
        }
        break;
    case 1:
        if (o->mode == 0) {
            if (stage_state_q.pos > 3500.0f) {
                o->drop = 0.0f;
                o->state = 4;
            }
        } else {
            if (o->speed < 0x200) {
                o->speed = o->speed + 4;
            }
            if (o->turn > 0x4000) {
                if (o->height < 34.0f) {
                    o->height = o->height + 0.2f;
                }
            }
            o->turn = o->turn + 0x120;
            if (o->turn < 0x8000) {
                f = (njCos(o->turn) + 1.0f) * 0.5f;
                g = 1.0f - f;
                o->pos.x = o->start.x * f + o->end.x * g;
                o->pos.y = o->start.y * f + o->end.y * g;
                o->pos.z = o->end.z * g + o->start.z * f;
            } else {
                o->pos.x = o->end.x;
                o->pos.y = o->end.y;
                o->pos.z = o->end.z;
                o->climb = 0.0f;
                o->timer = 0;
                o->state = o->state + 1;
            }
        }
        break;
    case 2:
        f = o->height;
        if (f > 26.0f) {
            o->height = f - 0.25f;
        }
        t16 = o->timer;
        o->timer = t16 + 1;
        if (t16 > 0x1E) {
            o->timer = 0;
            o->state = o->state + 1;
        }
        break;
    case 3:
        f = o->height;
        if (f > 26.0f) {
            o->height = f - 0.25f;
        }
        if (stage_state_q.pos > 3800.0f) {
            o->climb = o->climb + 0.005f;
            o->height = o->height + o->climb;
            if (o->height > 40.0f) {
                task_end(o);
                return;
            }
        }
        break;
    case 4:
        f = o->drop;
        if (f < 0.5f) {
            o->drop = f + 0.01f;
        }
        o->pos.y = o->pos.y + o->drop;
        if (o->pos.y > 90.0f) {
            task_end(o);
            return;
        }
        break;
    }
    o->phase = o->phase + o->speed;
}

/* 8C096C54: makes a ring (task orbit_ring_update, work 0x40, list 4) from pts: its start (pts 0 to 2) and its end
   (pts 6 to 8); then its twelve spokes, three on one side and three on the other, round the ring */
OrbitRing *orbit_ring_create(Float *pts)
{
    OrbitRing *o;
    Uint32 which, angle, count, index;

    o = task_create(orbit_ring_update, 0, 0x40, 4);
    if (o != 0) {
        o->state = 0;
        o->mode = 0;
        o->timer = 0;
        o->start.x = pts[0];
        o->pos.x = pts[0];
        o->start.y = pts[1];
        o->pos.y = pts[1];
        o->start.z = pts[2];
        o->pos.z = pts[2];
        o->end.x = pts[6];
        o->end.y = pts[7];
        o->end.z = pts[8];
        o->turn = 0;
        o->height = 25.0f;
        o->phase = rand16();
        o->speed = 0x80;
    }
    which = 0;
    angle = 0;
    count = 0;
    index = 0;
    do {
        orbit_ring_spoke_make(o, angle, which, index);
        count = count + 1;
        if (count == 3) {
            which = which ^ 1;
            count = 0;
        }
        index = index + 1;
        angle = angle + 0x1555;
    } while ((index & 0xFF) < 12);
    return o;
}

/* 8C096E34: makes a spoke (object FUN_8c09419c, update orbit_ring_spoke_update, work: the ring, its angle, its slot
   at index * 16) and places it; its delta is nothing yet */
void orbit_ring_spoke_make(OrbitRing *o, Sint32 angle, Uint8 which, Uint8 index)
{
    Uint8 init[0x3C];
    OrbitPart *part;
    OrbitSpoke *s;

    *(Uint32 *)&init[0x00] = 0;
    *(Uint32 *)&init[0x04] = 0;
    *(Uint32 *)&init[0x08] = 0;
    *(Uint32 *)&init[0x0C] = 0;
    *(Uint32 *)&init[0x10] = 0;
    *(Uint32 *)&init[0x14] = 0;
    init[0x38] = which;
    part = FUN_8c09419c(init, 0xC);
    if (part != 0) {
        part->update = orbit_ring_spoke_update;
        s = part->spoke;
        s->slot = index << 4;
        s->state = 0;
        s->ring = o;
        s->angle = angle;
        orbit_ring_spoke_place(part);
        part->delta.z = 0.0f;
        part->delta.y = 0.0f;
        part->delta.x = 0.0f;
    }
}

/* 8C096DC0: a spoke's update: while its ring is alive (its header's dying byte at 0), it is placed again, and its
   delta is how far it moved; returns 1 when the ring has ended */
Sint32 orbit_ring_spoke_update(OrbitPart *part)
{
    Float x, y, z;
    Sint32 dead;

    dead = ((Uint8 *)part->spoke->ring)[-0x17] != 0;
    if (!dead) {
        x = part->pos.x;
        y = part->pos.y;
        z = part->pos.z;
        orbit_ring_spoke_place(part);
        part->delta.x = part->pos.x - x;
        part->delta.y = part->pos.y - y;
        part->delta.z = part->pos.z - z;
    }
    return dead;
}

/* 8C096D48: puts a spoke on its ring: round the ring's centre at its radius and its angle (the ring's phase plus
   the spoke's), the height flattened by 1.3, the ring's z */
void orbit_ring_spoke_place(OrbitPart *part)
{
    OrbitSpoke *s = part->spoke;
    OrbitRing *o = s->ring;
    Float sn, cs;

    sn = njSin(o->phase + s->angle);
    cs = njCos(o->phase + s->angle);
    part->pos.x = o->height * sn + o->pos.x;
    part->pos.y = (o->height * cs + o->pos.y) * 1.3f;
    part->pos.z = o->pos.z;
}

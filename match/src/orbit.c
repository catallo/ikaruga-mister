/* orbit.c: the orbiting parts (and the arm: orbit_arm_make's objects swing in, wait, fire and fall away). An orbit (orbit_make, task on list 3, its update orbit_update) circles its parent's
   place at a radius of 12 and an angle that goes on 0x100 a frame (its direction bit). It follows the parent's
   place until the parent is dying; then it falls (its speed up to 0.5). While it follows, it fires a shot every
   0x80 frames (its kind by the direction bit). */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "orbit.h"

extern void *FUN_8c09419c(void *data, Sint32 size);      /* 8C09419C: a generic object (task on list 3, size + 0x7C) */
extern Sint32 FUN_8c094550(Sint32 n, void *pos);         /* 8C094550: an angle for a point (not named) */
extern Float rand_f(void);                                /* 8C07954C: -1 to 1 */
extern void wisp_aim_a(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang);   /* 8C091748 (wisp.c) */

/* 8C0975D8: an orbit's place: on the circle of its radius about its centre, at its angle */
void orbit_place(void *work)
{
    Orbit *o = work;
    OrbitSub *s = o->sub;
    Float sn;
    Float cs;

    sn = njSin(s->angle);
    cs = njCos(s->angle);
    o->x = s->radius * sn + s->cx;
    o->y = s->radius * cs + s->cy;
    o->z = s->cz;
}

/* 8C097638: an orbit's update: state 0 follows its parent (on to state 2 when the parent is dying, to state 1 when
   the parent's kind is over 1); state 1 follows and fires a shot each 0x80 frames; state 2 falls: its centre down
   by the speed (up to 0.5), its z damped. Then its angle goes on and its place and move are set. Returns 1 when
   its byte 0 is set in state 2 (and does nothing more), else 0. */
Sint32 orbit_update(void *work)
{
    Orbit *o = work;
    OrbitSub *s = o->sub;
    Orbit *p = s->parent;
    Sint32 kind;
    Sint32 ang;

    if (U8(o->state) == 0) {
        if (((Task *)p - 1)->dying != 0) {
            s->speed = 0.0f;
            o->state = 2;
        } else if (U8(p->kind) > 1) {
            s->counter = 0;
            o->state = o->state + 1;
        } else {
            s->cx = p->x;
            s->cy = p->y;
            s->cz = p->z;
        }
    } else if (U8(o->state) == 1) {
        s->counter = s->counter + 1;
        if ((s->counter & 0x7F) == 0) {
            kind = (o->flags & 1) == 0 ? 0x22 : 0x11;
            ang = FUN_8c094550(2, &o->x);
            wisp_aim_a(0.4f, kind, (NJS_POINT3 *)&o->x, ang);
        }
        if (((Task *)p - 1)->dying != 0) {
            s->speed = 0.0f;
            o->state = o->state + 1;
        } else {
            s->cx = p->x;
            s->cy = p->y;
            s->cz = p->z;
        }
    } else if (U8(o->state) == 2) {
        if (U8(o->done) != 0) {
            return 1;
        }
        if (s->speed < 0.5f) {
            s->speed = s->speed + 0.005f;
        }
        s->cy = s->cy + s->speed;
        s->cz = s->cz * 0.95f;
    }
    if ((o->flags & 1) == 0) {
        s->angle = s->angle - 0x100;
    } else {
        s->angle = s->angle + 0x100;
    }
    o->dx = o->x;
    o->dy = o->y;
    orbit_place(o);
    o->dx = o->x - o->dx;
    o->dy = o->y - o->dy;
    return 0;
}

/* 8C09780C: makes an orbit of a kind about a parent, at an angle: its centre is the parent's place, its radius
   12, its update orbit_update. Its record for FUN_8c09419c is zeroed but for the kind. */
void orbit_make(Uint8 kind, void *parent, Sint32 angle)
{
    OrbitRec rec;
    Orbit *o;

    rec.zero[0] = 0;
    rec.zero[1] = 0;
    rec.zero[2] = 0;
    rec.zero[3] = 0;
    rec.zero[4] = 0;
    rec.zero[5] = 0;
    rec.kind = kind;
    o = FUN_8c09419c(&rec, 0x3C);
    if (o != 0) {
        o->kind = o->kind | 8;
        o->update = orbit_update;
        o->sub->parent = parent;
        o->sub->cx = ((Orbit *)parent)->x;
        o->sub->cy = ((Orbit *)parent)->y;
        o->sub->cz = ((Orbit *)parent)->z;
        orbit_place(o);
        o->unk_18 = 0;
        o->sub->angle = angle;
        o->sub->radius = 12.0f;
    }
}

/* 8C0978C4: an arm's update (an object of FUN_8c09419c's, its update at +0x74). State 0 swings in from where it
   started (its swing angle up by 0x100 a frame to 0x10000: y first, then x and z once past half way, its tilt
   with the swing); state 1 waits 0x20 frames; state 2 fires a wisp shot at the ship on the first frame of each
   0x20 (on the rounds its direction bits pick) and turns by 0x400 a frame, after 6 rounds it goes to state 3, which
   flies it off sideways (its speed up to 1.5, its tilt by it). Its place follows from its angle (orbit_place) and
   its move in the frame. Returns 1 when it has finished the swing and its byte 0 is set, else 0. */
Sint32 orbit_arm_update(void *work)
{
    Orbit *o = work;
    OrbitSub *s = o->sub;
    Float f, g;
    Sint32 kind;
    Sint32 bit;
    Uint16 c;

    if (s->swing == 0x10000 && o->done != 0) {
        return 1;
    }
    if (U8(o->state) == 0) {
        if (s->swing < 0x10000) {
            s->swing = s->swing + 0x100;
            f = (njCos(s->swing >> 1) + 1.0f) * 0.5f;
            g = 1.0f - f;
            s->cy = s->from[1] * f + s->to[1] * g;
            if (s->swing > 0x8000) {
                f = (njCos(s->swing - 0x8000) + 1.0f) * 0.5f;
                g = 1.0f - f;
                s->cx = s->from[0] * f + s->to[0] * g;
                s->cz = s->from[2] * f + s->to[2] * g;
            }
            o->ang[0] = -((0x10000 - s->swing) >> 4);
        } else {
            s->round = 0;
            o->state = 1;
        }
    } else if (U8(o->state) == 1) {
        c = s->counter;
        s->counter = c + 1;
        if (c > 0x20) {
            s->counter = 0;
            o->state = o->state + 1;
        }
    } else if (U8(o->state) == 2) {
        if (s->counter == 0) {
            bit = s->round & 1;
            if ((o->flags & 2) != 0) {
                bit = bit ^ 1;
            }
            if (U8(bit) != 0) {
                kind = (o->flags & 1) == 0 ? 0x22 : 0x11;
                wisp_aim_a(0.4f, kind, (NJS_POINT3 *)&o->x, FUN_8c094550(2, &o->x));
            }
        }
        s->counter = s->counter + 1;
        if ((Uint16)s->counter >= 0x20) {
            s->round = s->round + 1;
            if (s->round > 5) {
                s->speed = 0.0f;
                o->state = 3;
            } else {
                s->counter = 0;
                o->state = 1;
            }
        }
        s->angle = s->angle + 0x400;
    } else if (U8(o->state) == 3) {
        if (s->speed < 1.5f) {
            s->speed = s->speed + 0.01f;
        }
        if (s->cx > 0.0f) {
            s->cx = s->cx + s->speed;
            o->dx = s->speed;
        } else {
            s->cx = s->cx - s->speed;
            o->dx = -s->speed;
        }
        o->ang[2] = (Sint32)(-o->dx * 6000.0f);
    }
    o->dx = o->x;
    o->dy = o->y;
    orbit_place(o);
    o->dx = o->x - o->dx;
    o->dy = o->y - o->dy;
    return 0;
}

/* 8C097B4C: makes an arm from a record (its place at +0x18, its start angle's high byte at +0x39): it starts at 4
   times the place's x, its y + 100 and a random z (-275 to -175) and swings in to the place; its radius 3.5.
   Returns it (0 with no memory). */
Orbit *orbit_arm_make(OrbitRec *rec)
{
    Orbit *o;
    OrbitSub *s;

    o = FUN_8c09419c(rec, 0x3C);
    if (o != 0) {
        o->update = orbit_arm_update;
        o->unk_18 = 0;
        s = o->sub;
        s->counter = 0;
        s->to[0] = rec->pos[0];
        s->to[1] = rec->pos[1];
        s->to[2] = rec->pos[2];
        s->from[0] = s->cx = s->to[0] * 4.0f;
        s->from[1] = s->cy = s->to[1] + 100.0f;
        s->from[2] = s->cz = rand_f() * 100.0f + -275.0f;
        s->swing = 0;
        orbit_place(o);
        s->angle = rec->angle_hi << 8;
        s->radius = 3.5f;
    }
    return o;
}

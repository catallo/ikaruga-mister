/* wheel_fire.c: the boss wheel's orbs and shots (wheel_fire.h). The wheel's update (8C0BA398) makes twelve orbs round
   itself (wheel_orb_make); its states make the aimed, spinning and wobbling shots, as parts (part.h) with a track. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "object.h"
#include "aim.h"
#include "wisp.h"
#include "ikmath.h"
#include "wheel_fire.h"

/* the shot's initial values, as part_make (body.c) takes them: a 0x3C struct */
typedef struct ShotInit {
    NJS_POINT3 pos;                 /* +0x00: the shot's place: at radius r about the parent, at its angle */
    Sint32 zero0;                   /* +0x0C */
    Sint32 limit;                   /* +0x10: 0x8000 when the speed is 0 or less, else 0 */
    Sint32 zero1;                   /* +0x14 */
    Uint8 unk_18[0x20];             /* +0x18: not set here */
    Uint8 kind;                     /* +0x38: the shot's kind (the caller's byte) */
    Uint8 unk_39[3];
} ShotInit;

extern void FUN_8c0bb7a4(void *work);    /* 8C0BB7A4: the orb's update (not named yet) */
extern void FUN_8c0bb648(void *work);    /* 8C0BB648: the orb's draw (not named yet) */
extern HitPart DAT_8c0f6a1c[];           /* 8C0F6A1C: the orb's hit parts (game data) */
extern Uint8 DAT_8c0f6a24[3];            /* 8C0F6A24: the orb's three colours (game data) */
extern Uint8 DAT_8c174e18;               /* 8C174E18: the colour's index (game variable) */

/* 8C0BB9F8: makes one of the wheel's orbs: a task (list 3, work 0x88) at radius 7.5 from the wheel's place, at the work's
   angle (rot_y); its hit object is team 0x35 (side 0) or 0x36 (side 1), 0x14 hit points, power 1, and not flagged 2;
   its colour is the byte of DAT_8c174e18 into the three colours, and its scale is n times that colour */
void wheel_orb_make(ShotParent *parent, Uint8 side, Sint32 angle, Sint8 n)
{
    WheelOrb *o;
    Uint8 colour[3];
    Uint8 team;

    o = task_create(FUN_8c0bb7a4, FUN_8c0bb648, 0x88, 3);
    if (o != 0) {
        colour[0] = DAT_8c0f6a24[0];
        colour[1] = DAT_8c0f6a24[1];
        colour[2] = DAT_8c0f6a24[2];
        o->p.culled = 0;
        o->unk_6d = 0;
        o->parent = parent;
        o->radius = 7.5f;
        o->angle = angle;
        team = 0x35;
        if (side != 0) {
            team = 0x36;
        }
        obj_make(o, &o->p.hit, team, 0x14, 1, DAT_8c0f6a1c, DAT_8c0f6a1c);
        o->p.hit.kind = o->p.hit.kind & 0xFFFD;
        o->p.pos.x = o->radius * njSin(o->p.rot_y) + parent->pos.x;
        o->p.pos.y = o->radius * njCos(o->p.rot_y) + parent->pos.y;
        o->p.pos.z = 0.0f;
        o->p.vel.z = 0.0f;
        o->p.vel.y = 0.0f;
        o->p.vel.x = 0.0f;
        o->unk_7c = 0;
        o->colour = colour[DAT_8c174e18];
        o->scale = n * o->colour;
        o->unk_6f = 0;
    }
}

/* 8C0BBB50: a shot's place: its velocity is its move from the last place (its place kept in the velocity first), and
   its place is at its radius from the parent's place, at its angle */
void wheel_place(Part *p, ShotTrack *s)
{
    p->vel.x = p->pos.x;
    p->vel.y = p->pos.y;
    p->pos.x = s->radius * njSin(s->angle) + s->parent->pos.x;
    p->pos.y = s->radius * njCos(s->angle) + s->parent->pos.y;
    p->vel.x = p->pos.x - p->vel.x;
    p->vel.y = p->pos.y - p->vel.y;
}

/* 8C0BBBD4: an aimed shot's step (a part_b): its timer goes up a frame; at its fire frame, when it is beyond 225 from the
   ship, a wisp goes from it (kind 0x11 or 0x22 by its team's side, its angle at the ship, speed 0.35). Its angle goes on
   by its speed and its travel by the speed's size: past 0x12000 it ends, and past 0x8000 it ends when out of the box
   (y 41.5, x 31.5). Returns 1 when it ends, else 0 */
Sint32 wheel_aim_step(void *work)
{
    PartB *p = work;
    ShotTrack *s = p->extra;
    Uint16 t;
    Sint32 kind;
    Sint32 ang;
    Sint32 sp;

    t = s->timer;
    s->timer = t + 1;
    if (t == s->fire_at && aim_beyond(225.0f, (Float *)&p->p.pos)) {
        kind = (p->p.hit.team & 1) == 0 ? 0x22 : 0x11;
        ang = aim_angle(2, (Float *)&p->p.pos);
        wisp_aim_a(0.35f, kind, &p->p.pos, ang);
    }
    sp = s->speed;
    if (sp <= 0) {
        sp = -sp;
    }
    s->travel = s->travel + sp;
    if (s->travel > 0x12000) {
        return 1;
    }
    if (s->travel > 0x8000) {
        if (p->p.pos.y > 41.5f || -41.5f > p->p.pos.y || p->p.pos.x > 31.5f || -31.5f > p->p.pos.x) {
            return 1;
        }
    }
    s->angle = s->angle + s->speed;
    wheel_place(&p->p, s);
    return 0;
}

/* 8C0BBCD8: makes an aimed shot (part_b_make, list 3, flag 4 on it): its place at radius r about the parent at the
   angle, its kind byte, its step wheel_aim_step, no velocity; its track has the parent, its angle and speed (none
   travelled), and fires at the frame fire_at. Its init's limit is 0x8000 for a speed of 0 or less */
void wheel_aim_make(Float r, Uint8 kind, ShotParent *parent, Sint32 angle, Sint32 speed, Uint16 fire_at)
{
    ShotInit init;
    PartB *p;
    ShotTrack *s;

    init.pos.x = r * njSin(angle) + parent->pos.x;
    init.pos.y = r * njCos(angle) + parent->pos.y;
    init.pos.z = 0.0f;
    init.zero0 = 0;
    init.limit = 0;
    if (speed < 1) {
        init.limit = 0x8000;
    }
    init.zero1 = 0;
    init.kind = kind;
    p = part_b_make((Sint32 *)&init, 40);
    if (p != 0) {
        p->flags = p->flags | 4;
        p->step = wheel_aim_step;
        p->p.vel.x = 0.0f;
        p->p.vel.y = 0.0f;
        p->p.vel.z = 0.0f;
        s = p->extra;
        s->parent = parent;
        s->radius = r;
        s->angle = angle;
        s->speed = speed;
        s->travel = 0;
        s->fire_at = fire_at;
        s->timer = 0;
    }
}

/* 8C0BBDBC: a spinning shot's step (a part_c): its angle goes on by its speed, its turn about Z goes back by eight
   times the speed, and its place and turn about Y follow (the turn is 0x4000 less the angle, to the side of its speed).
   Its travel: past 0x10000 it ends, and past 0x8000 it ends when out of the box. Returns 1 when it ends, else 0 */
Sint32 wheel_spin_step(void *work)
{
    PartC *p = work;
    ShotTrack *s = p->extra;
    Sint32 sp;

    sp = s->speed;
    if (sp <= 0) {
        sp = -sp;
    }
    s->travel = s->travel + sp;
    if (s->travel > 0x10000) {
        return 1;
    }
    if (s->travel > 0x8000) {
        if (p->p.pos.y > 41.5f || -41.5f > p->p.pos.y || p->p.pos.x > 31.5f || -31.5f > p->p.pos.x) {
            return 1;
        }
    }
    s->angle = s->angle + s->speed;
    p->p.rot_z = p->p.rot_z - s->speed * 8;
    wheel_place(&p->p, s);
    if (s->speed > 0) {
        p->p.rot_y = -0x4000 - s->angle;
    } else {
        p->p.rot_y = 0x4000 - s->angle;
    }
    return 0;
}

/* 8C0BBE84: makes a shot as a part_c (part_c_make, list 3, 0x28 bytes of track): its place at radius r about the parent
   at the angle, with its kind byte, its step, its velocity none; flag 0 makes it a kill of 0x42 (bit 2 of its flags).
   Its track has the parent, the radius, the angle and the speed, nothing travelled, the timer 0 and fire_at 0. Returns it
   (0 when there is no room) */
PartC *wheel_part_make(Float r, Sint32 (*step)(void *work), Uint8 kind, ShotParent *parent, Sint32 angle,
                       Sint32 speed, Uint8 flag)
{
    ShotInit init;
    PartC *p;
    ShotTrack *s;

    init.pos.x = r * njSin(angle) + parent->pos.x;
    init.pos.y = r * njCos(angle) + parent->pos.y;
    init.pos.z = 0.0f;
    init.zero0 = 0;
    init.limit = 0;
    if (speed < 1) {
        init.limit = 0x8000;
    }
    init.zero1 = 0;
    init.kind = kind;
    p = part_c_make((Sint32 *)&init, 40);
    if (p != 0) {
        p->step = step;
        if (flag == 0) {
            p->flags = p->flags | 4;
        }
        p->p.vel.x = 0.0f;
        p->p.vel.y = 0.0f;
        p->p.vel.z = 0.0f;
        s = p->extra;
        s->parent = parent;
        s->radius = r;
        s->angle = angle;
        s->speed = speed;
        s->timer = 0;
        s->fire_at = 0;
        s->travel = 0;
    }
    return p;
}

/* 8C0BBF74: a spinning shot of kind, from the wheel at the angle, with its speed and radius r: a wheel_part_make with
   wheel_spin_step, not a kill of 0x42 (flag 0) */
void wheel_spin_fire(Uint8 kind, ShotParent *parent, Sint32 angle, Sint32 speed, Float r)
{
    wheel_part_make(r, wheel_spin_step, kind, parent, angle, speed, 0);
}

/* 8C0BBF9C: a wobbling shot's step (a part_c). Its travel goes up by its speed's size: past 0x10000 it ends, and past
   0x8000 it ends when out of the box. State 0 becomes 1 once the travel is past 0x8000. State 1: the phase goes up by
   0x200; while it is under 0x8000 the radius is the centre plus 2.5 times the sine of half the phase (negated for side 1),
   the speed is the amplitude times the cosine of the phase, and the turn about X is the phase; then the phase is 0x8000
   or more: the speed is the amplitude's negative, the radius the centre plus 2.5 (-2.5 for side 1), the turn about X is
   0x8000, and the state becomes 2. Each frame the angle goes on by the speed, the turn about Z goes back by eight times the
   speed once the phase is past 0x8000, the place follows, and the turn about Y is 0x4000 (or -0x4000) less the angle */
Sint32 wheel_wobble_step(void *work)
{
    PartC *p = work;
    ShotTrack *s = p->extra;
    Float w;
    Sint32 sp;

    sp = s->speed;
    if (sp <= 0) {
        sp = -sp;
    }
    s->travel = s->travel + sp;
    if (s->travel > 0x10000) {
        return 1;
    }
    if (s->travel > 0x8000) {
        if (p->p.pos.y > 41.5f || -41.5f > p->p.pos.y || p->p.pos.x > 31.5f || -31.5f > p->p.pos.x) {
            return 1;
        }
    }
    if (p->unk_68 == 0) {
        if (s->travel > 0x8000) {
            p->unk_68 = p->unk_68 + 1;
        }
    } else if (p->unk_68 == 1) {
        s->phase = s->phase + 0x200;
        if (s->phase < 0x8000) {
            w = njSin(s->phase >> 1) * 2.5f;
            if (s->side != 0) {
                w = -w;
            }
            s->radius = s->home + w;
            s->speed = (Sint32)(s->amp * njCos(s->phase));
            p->p.rot_x = s->phase;
        } else {
            s->speed = -s->amp;
            if (s->side == 0) {
                w = 2.5f;
            } else {
                w = -2.5f;
            }
            s->radius = s->home + w;
            p->p.rot_x = 0x8000;
            p->unk_68 = p->unk_68 + 1;
        }
    }
    s->angle = s->angle + s->speed;
    if (s->phase > 0x8000) {
        p->p.rot_z = p->p.rot_z - s->speed * 8;
    }
    wheel_place(&p->p, s);
    if (s->amp > 0) {
        p->p.rot_y = -0x4000 - s->angle;
    } else {
        p->p.rot_y = 0x4000 - s->angle;
    }
    return 0;
}

/* 8C0BC138: a wobbling shot: a wheel_part_make with wheel_wobble_step (its flag 1: no kill flag), its track's side, its
   centre at its radius, its amplitude the speed, its phase 0 */
void wheel_wobble_fire(Uint8 side, Uint8 kind, ShotParent *parent, Sint32 angle, Sint32 speed, Float r)
{
    PartC *p;
    ShotTrack *s;

    p = wheel_part_make(r, wheel_wobble_step, kind, parent, angle, speed, 1);
    if (p != 0) {
        s = p->extra;
        s->home = s->radius;
        s->side = side;
        s->amp = s->speed;
        s->phase = 0;
    }
}

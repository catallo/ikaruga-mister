/* arc_part.c: an arc part (arc_part.h): a family B part that moves round a centre on an arc. arc_place puts it at its
   place on the arc; arc_make makes one from a stage record (its step, 8C0A8700, is not in this file yet). */
#include "sdk.h"
#include "part.h"
#include "task.h"
#include "camera.h"
#include "game.h"
#include "spark_part.h"
#include "kill_burst.h"
#include "area.h"
#include "sound.h"
#include "arc_part.h"

/* 8C0A867C: puts the arc part b at its place: the radius r times the sine of its radius angle b, plus its radius base,
   turned by its place angle a (x by sin a, y by cos a); z is the centre's. Then its radius angle b goes on by 0x180 */
void arc_place(PartB *b, Float r)
{
    ArcExtra *x = b->extra;
    Float rr = r;
    Float s1 = njSin(x->a);
    Float c1 = njCos(x->a);
    Float fv;

    fv = rr * njSin(x->b) + x->rad;
    x->b = x->b + 0x180;
    b->p.pos.x = fv * s1 + x->cx;
    b->p.pos.y = fv * c1 + x->cy;
    b->p.pos.z = x->cz;
}

/* 8C0A8700: the arc part's step (arc_make; its room is an ArcExtra). Its kind (+0) decides: 0 ends once it is culled
   below the field (its y under 0). Kind 1: state 0 waits until its centre y (cy) is past 2; state 1 shrinks its drop
   (x0.8) and counts its timer to 400, then its speed is 0; state 2 ends (1) when culled, else its speed goes up by
   0.005 and it adds the speed to its radius base and its z. Kind 2: state 0 shrinks its z by 0.975 until it is 0.1 or
   less, then its z is 0 and it is state 1; states 0 and 1 then count the radius base (below 0 is state 2) down by 0.175;
   state 2 ends it when it is off the field (x past 30, y past 40); where the area probe finds it, it reverses its
   velocity, bursts (kill_burst 1.75, 0xC2) with the sound 0x11B and ends; else its radius base goes down by 0.175.
   Then (kinds other than 2) its centre y goes by its drop, and its second angle by its rate; the place goes round its
   centre (arc_place at 1.75 for kind 0, 0.75 for kind 1, else 0), and its velocity is the place's change; a kind 2 part's
   velocity is set from its angle instead (negated when its radius base is under 0). Returns 0 (1 when it ends) */
Sint32 arc_part_step(void *work)
{
    PartB *b = work;
    ArcExtra *x = b->extra;
    Uint8 st;
    Float ox, oy, sn, cs, r;

    if (x->kind == 0) {
        if (b->p.pos.y < 0.0f && b->p.culled != 0) {
            return 1;
        }
    } else if (x->kind == 1) {
        st = U8(b->unk_68);
        if (st == 0) {
            if (x->cy < 2.0f) {
                x->timer = 0;
                b->unk_68 = b->unk_68 + 1;
            }
        } else if (st == 1) {
            x->drop = x->drop * 0.8f;
            x->timer = x->timer + 1;
            if (x->timer > 400) {
                x->speed = 0.0f;
                b->unk_68 = b->unk_68 + 1;
            }
        } else if (st == 2) {
            if (b->p.culled != 0) {
                return 1;
            }
            x->speed = x->speed + 0.005f;
            x->rad = x->rad + x->speed;
            x->cz = x->cz + x->speed;
        }
    } else if (x->kind == 2) {
        st = U8(b->unk_68);
        if (st == 0) {
            if (x->cz > 0.1f) {
                x->cz = x->cz * 0.975f;
            } else {
                x->cz = 0.0f;
                b->unk_68 = b->unk_68 + 1;
            }
        }
        if (st == 0 || st == 1) {
            if (x->rad < 0.0f) {
                b->unk_68 = b->unk_68 + 1;
            }
            x->rad = x->rad - 0.175f;
        } else if (st == 2) {
            if (b->p.pos.x > 30.0f || b->p.pos.x < -30.0f || b->p.pos.y > 40.0f || b->p.pos.y < -40.0f) {
                return 1;
            }
            if (area_probe((Float *)&b->p.pos) != 0) {
                b->p.vel.x = -b->p.vel.x;
                b->p.vel.y = -b->p.vel.y;
                kill_burst(1.75f, 0xC2, &b->p.pos, &b->p.vel, 0x3FFF);
                snd_shot_play(&b->p.pos, 0x11B);
                return 1;
            }
            x->rad = x->rad - 0.175f;
        }
    }
    if (x->kind != 2) {
        x->cy = x->cy + x->drop;
    }
    x->a = x->a + x->rate;
    ox = b->p.pos.x;
    oy = b->p.pos.y;
    if (x->kind < 2) {
        r = x->kind == 0 ? 1.75f : 0.75f;
    } else {
        r = 0.0f;
    }
    arc_place(b, r);
    if (x->kind == 2) {
        sn = njSin(x->a);
        cs = njCos(x->a);
        if (x->rate > 0) {
            b->p.vel.x = cs * 0.75f;
            b->p.vel.y = -sn * 0.75f;
        } else {
            b->p.vel.x = -cs * 0.75f;
            b->p.vel.y = sn * 0.75f;
        }
        if (x->rad < 0.0f) {
            b->p.vel.x = -b->p.vel.x;
            b->p.vel.y = -b->p.vel.y;
        }
    } else {
        b->p.vel.x = b->p.pos.x - ox;
        b->p.vel.y = b->p.pos.y - oy;
    }
    return 0;
}

/* 8C0A8A20: makes an arc part from the record src (48 extra bytes): its step 8C0A8700; its centre from the record's
   first three floats, its radius from +0x18; its radius angle 0, its place angle from bytes +0x39 and +0x3A, its turn
   rate from +0x3B and +0x3C (negated when +0x3D is not 0); its kind from +0x3F (2 sets the part's flags bit 2); its
   drop -0.1; placed with radius 1.75; its velocity 0. Returns the part, 0 when no task was made */
PartB *arc_make(Uint8 *src)
{
    PartB *b = part_b_make((Sint32 *)src, 48);
    ArcExtra *x;

    if (b != 0) {
        b->step = arc_part_step;
        x = b->extra;
        x->cx = *(Float *)(src + 0x00);
        x->cy = *(Float *)(src + 0x04);
        x->cz = *(Float *)(src + 0x08);
        x->rad = *(Float *)(src + 0x18);
        x->b = 0;
        x->a = ((Uint32)src[0x39] << 8) | src[0x3A];
        x->rate = (Sint16)(((Uint32)src[0x3B] << 8) | src[0x3C]);
        if (src[0x3D] != 0) {
            x->rate = -x->rate;
        }
        x->kind = src[0x3F];
        if (x->kind == 2) {
            b->flags = b->flags | 4;
        }
        x->drop = -0.1f;
        arc_place(b, 1.75f);
        b->p.vel.z = 0.0f;
        b->p.vel.y = 0.0f;
        b->p.vel.x = 0.0f;
    }
    return b;
}

/* 8C0A8B1C: the step of a turned shot (part_b_shot_make of spark_part.c; its room is a ShotExtra, whose u16 at +2 is
   its timer, and whose float at +0x28 is its speed). State 0 waits until the camera is on: then its draw is part_b_draw,
   its timer 0, state 1. State 1 counts the timer to 750: then its speed 0, state 2. State 2 ends (returns 1) when the
   part is culled; else its speed goes up by 0.001 and is added to its radius base and to its z. Then, while its angle
   (+0x24) is under 0x4000, the angle goes up by 0x60 (to 0x4000 at most) and the radius base is (1 - sin) x 40 + speed.
   Its second angle (+0x1C) goes up by its rate (+0x20). Its place moves round the centre (arc_place at 0.75), and its
   velocity is the place's change. Returns 0 (1 when it ends) */
Sint32 turned_shot_step(void *work)
{
    PartB *b = work;
    ShotExtra *x = b->extra;
    Uint16 *timer = (Uint16 *)((Uint8 *)x + 2);
    Float *speed = (Float *)x->unk_28;
    Float ox, oy;

    if (U8(b->unk_68) == 0) {
        if (DAT_8c1e7e90->on == 1) {
            ((Task *)b - 1)->draw = part_b_draw;
            *timer = 0;
            b->unk_68 = b->unk_68 + 1;
        }
    } else if (U8(b->unk_68) == 1) {
        *timer = *timer + 1;
        if (*timer == 0x2EE) {
            *speed = 0.0f;
            b->unk_68 = 2;
        }
    } else if (U8(b->unk_68) == 2) {
        if (b->p.culled != 0) {
            return 1;
        }
        *speed = *speed + 0.001f;
        x->r_base = x->r_base + *speed;
        x->home.z = x->home.z + *speed;
    }
    if (x->unk_24 < 0x4000) {
        x->unk_24 = x->unk_24 + 0x60;
        if (x->unk_24 > 0x3FFF) {
            x->unk_24 = 0x4000;
        }
        x->r_base = (1.0f - njSin(x->unk_24)) * 40.0f + x->speed;
    }
    x->a1c = x->a1c + (Sint32)x->a20;
    ox = b->p.pos.x;
    oy = b->p.pos.y;
    arc_place(b, 0.75f);
    b->p.vel.x = b->p.pos.x - ox;
    b->p.vel.y = b->p.pos.y - oy;
    return 0;
}

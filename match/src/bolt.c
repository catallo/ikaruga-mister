/* bolt.c: the emitted bolts. A bolt (bolt_create, task bolt_update, list 4) flies by its speed; it ends when it
   leaves the field (its margin is 0 at creation) or the stage's area probe says it is in an area, or its anim ends.
   bolt_aim and its callers make one at an angle and a speed from the origin. */
#include "sdk.h"
#include "task.h"
#include "area.h"
#include "ikmath.h"
#include "script.h"
#include "bolt.h"

extern void FUN_8c090d34(void *work);                 /* 8C090D34: a bolt's end when its anim has ended (not named) */
extern void FUN_8c09093c(void *work);                 /* 8C09093C: a bolt's end on a hit (not named) */
extern void FUN_8c091028(void *work);                 /* 8C091028: a bolt's draw (not named) */
extern void FUN_8c08a394(void *anim, Uint32 a, Uint32 b, Uint32 c, Uint32 d, Uint32 e);  /* 8C08A394: sets the anim */
extern Uint8 DAT_8c0e0814[];                          /* 8C0E0814: the anim's table */

/* 8C0910FC: a bolt's update: ends when it is past the field's edges (30 by 40, plus its margin), or its anim
   ended (FUN_8c090d34), or its area probe is inside an area or the stage flags say so (FUN_8c09093c); else it
   flies, and its counter goes up every other frame (0 to 3) */
void bolt_update(void *work)
{
    Bolt *b = work;
    Uint8 frame;

    if (b->x < -30.0f - b->bound || b->bound + 30.0f < b->x || b->y < -40.0f - b->bound ||
        b->bound + 40.0f < b->y) {
        task_end(b);
    } else if (*(Sint16 *)(b->anim + 8) == 0) {
        FUN_8c090d34(b);
        task_end(b);
    } else if (area_probe(&b->x) == 0 && b->anim[3] == 0 && (((Uint8 *)&stage_state_q)[0x2C] & 2) == 0) {
        b->x = b->x + b->vel[0];
        b->y = b->y + b->vel[1];
        frame = b->frame;
        b->frame = frame + 1;
        if ((frame & 1) != 0) {
            b->counter = b->counter + 1;
            b->counter = b->counter & 3;
        }
    } else {
        FUN_8c09093c(b);
        task_end(b);
    }
}

/* 8C09120C: makes a bolt (task bolt_update, draw FUN_8c091028, work 0x74, list 4): its place from pos (size: pos z,
   or 1.0005 for 0), its speed from vel, the anim of kind (its byte p3), sub, param6; flags from sub and the byte
   at +0x22 */
Bolt *bolt_create(Uint32 kind, Uint32 sub, Uint32 p3, NJS_POINT3 *pos, Float *vel, Sint32 param6)
{
    Bolt *b;

    b = task_create(bolt_update, FUN_8c091028, 0x74, 4);
    if (b != 0) {
        b->x = pos->x;
        b->y = pos->y;
        b->unk_08 = 0.0f;
        if (pos->z == 0.0f) {
            b->size = 1.0005f;
        } else {
            b->size = pos->z;
        }
        b->vel[0] = vel[0];
        b->vel[1] = vel[1];
        b->vel[2] = vel[2];
        b->bound = 0.0f;
        FUN_8c08a394(b->anim, p3, 1, 1, (Uint32)DAT_8c0e0814, (Uint32)DAT_8c0e0814);
        if (sub == 0) {
            b->flags = 0;
        } else {
            b->flags = 2;
        }
        if ((b->anim[2] & 1) == 0) {
            b->flags = b->flags | 0x10000;
        }
        b->flags = b->flags | 0x800000;
        b->counter = 0;
        b->frame = 0;
        b->param6 = param6;
        b->kind = kind;
        b->sub = sub;
    }
    return b;
}

/* 8C091320: a bolt at pos, flying at speed at the angle ang (its velocity from polar_point, through the identity
   matrix); ang is also the bolt's param6 */
void bolt_aim(Float speed, Uint32 kind, Uint32 sub, Uint32 p3, NJS_POINT3 *pos, Sint32 ang)
{
    NJS_POINT3 vel;

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(speed, ang, &vel);
    njPopMatrixEx();
    bolt_create(kind, sub, p3, pos, (Float *)&vel, ang);
}

/* 8C091394: bolt_aim with kind 0x10404 and no sub */
void bolt_aim_a(Float speed, Uint32 p3, NJS_POINT3 *pos, Sint32 ang)
{
    bolt_aim(speed, 0x10404, 0, p3, pos, ang);
}

/* 8C0913BC: a bolt at pos flying at vel (kind 0x10508, no sub) */
void bolt_fire(Uint32 p1, NJS_POINT3 *pos, Float *vel, Sint32 p4)
{
    bolt_create(0x10508, 0, p1, pos, vel, p4);
}

/* 8C0913E4: bolt_aim with kind 0x10508 and no sub */
void bolt_aim_b(Float speed, Uint32 p3, NJS_POINT3 *pos, Sint32 ang)
{
    bolt_aim(speed, 0x10508, 0, p3, pos, ang);
}

/* 8C09140C: bolt_aim with kind 0x10504 and no sub */
void bolt_aim_c(Float speed, Uint32 p3, NJS_POINT3 *pos, Sint32 ang)
{
    bolt_aim(speed, 0x10504, 0, p3, pos, ang);
}

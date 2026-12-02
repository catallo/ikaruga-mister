/* homer.c: makes a homing shot (task on list 4, work 0xAC): its place and size from pos, its velocity from the
   speed and angle (through the identity matrix), a flickering sprite, and, when it has a target, its angle toward
   it and a reach of a fifth of their distance */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "collide.h"
#include "object.h"
#include "homer.h"

extern void FUN_8c0922c4(void *work);                 /* 8C0922C4: a homing shot's update (not named) */
extern void FUN_8c092114(void *work);                 /* 8C092114: its draw (not named) */
extern Uint32 rand16(void);                           /* 8C079530 */
extern Float rand_f(void);                            /* 8C07954C: -1 to 1 */
extern HitPart DAT_8c0e0864[];                        /* 8C0E0864: the shot's parts */

/* 8C0926D4: makes a homing shot at pos (size: its z, or 1.0003 for 0) flying at speed at the angle ang, hit object
   of team, base the size of its sprite; flags: bit 0 clear: the sprite is added; bit 1: flicker range 7, else 15;
   bit 3: no trail; bit 4: up to 3 trail sparks. With a target it turns toward it. Returns its work */
Homer *homer_create(Float speed, Float base, Sint32 owner, Uint8 flags, Uint32 team, NJS_POINT3 *pos, Sint32 ang,
                    Float *target)
{
    Homer *h;
    NJS_POINT3 vel;
    Float dx, dy;

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(speed, ang, &vel);
    njPopMatrixEx();
    h = task_create(FUN_8c0922c4, FUN_8c092114, 0xAC, 4);
    if (h != 0) {
        h->owner = owner;
        h->x = pos->x;
        h->y = pos->y;
        if (pos->z == 0.0f) {
            h->size = 1.0003f;
        } else {
            h->size = pos->z;
        }
        h->unk_08 = 0.0f;
        h->vel[0] = vel.x;
        h->vel[1] = vel.y;
        h->vel[2] = vel.z;
        h->bound = 0.0f;
        h->base = base;
        h->trail = 0;
        h->angle = ang;
        if ((flags & 2) != 0) {
            h->flick_base = 0x11000;
            h->flick_mask = 7;
        } else {
            h->flick_base = 0x11000;
            h->flick_mask = 15;
        }
        h->flick = (h->flick_mask & rand16()) + h->flick_base;
        h->spin = h->base * (rand_f() * 0.125f + 1.0f);
        h->target = target;
        h->unk_a8 = 0;
        if (h->target != 0) {
            dx = h->target[0] - h->x;
            dy = h->target[1] - h->y;
            h->angle = (Sint32)(atan2f(-dx, dy) * RAD_TO_ANG);
            h->reach = njSqrt(dx * dx + dy * dy) / 5.0f;
        } else {
            h->reach = h->base;
        }
        h->unk_80 = 0;
        obj_init(&h->hit, team, 1, 1, DAT_8c0e0864, DAT_8c0e0864);
        h->flags = ((h->hit.team & 1) == 0) << 16 | 0x800002;
        if ((flags & 1) == 0) {
            h->flags = h->flags | 0x1000000;
        }
        h->trail_col = ((h->hit.team & 1) == 0) << 16 | 0x21800000;
        if ((flags & 8) == 0) {
            h->trail_on = 1;
        } else {
            h->trail_on = 0;
        }
        if ((flags & 0x10) == 0) {
            h->trail_max = 1;
        } else {
            h->trail_max = 3;
        }
    }
    return h;
}

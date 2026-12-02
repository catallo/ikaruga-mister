/* hop_part.c: hopping parts. hop_make makes a family A part (part_a_make, extra 0x24) from the record: its centre the
   record's x, y, z, its swing radius the record's +0x18, its climb the record's +0x1C, its top the record's +0x20; its step
   hop_step climbs it and swings it (hop_place); at its top it slows (accel -climb / 32), its swing turns to the half turn,
   and it ends once it is culled. hop_place sets its heading from its velocity. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "area_burst.h"
#include "hop_part.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the rise a frame (not named yet) */
extern Float atan2f(Float y, Float x);  /* 8C077FC0: the C library's atan2f */

/* 8C0AF124: places an hop part: its velocity is its last move; x is the swing (rx * cos(angle)) plus the centre's; its
   height climbs by its climb, y is the height plus the centre's; its angle (rot_y) is its heading, atan2f(-vx, vy) */
void hop_place(void *work)
{
    PartA *a = work;
    HopFx *o = a->extra;
    Float c;

    a->p.vel.x = a->p.pos.x;
    a->p.vel.y = a->p.pos.y;
    c = njCos(o->angle);
    a->p.pos.x = o->rx * c + o->x;
    o->h += o->vy;
    a->p.pos.y = o->h + o->y;
    a->p.vel.x = a->p.pos.x - a->p.vel.x;
    a->p.vel.y = a->p.pos.y - a->p.vel.y;
    a->p.rot_y = (Angle)(atan2f(-a->p.vel.x, a->p.vel.y) * 10430.381f);
}

/* 8C0AF1C0: an hop part's step (its state in unk_68). 0: when the height is above the top, the accel is -climb / 32 and
   state 1. 1: the swing's angle up by 0x200, the climb up by the accel; at 0x8000 state 2. 2: ends (1) once culled.
   Else the centre rises by DAT_8c200df4, and the part is placed */
Sint32 hop_step(void *work)
{
    PartA *a = work;
    HopFx *o = a->extra;

    if (a->unk_68 == 0) {
        if (o->top < o->h) {
            o->accel = -o->vy / 32.0f;
            a->unk_68 += 1;
        }
    } else if (a->unk_68 == 1) {
        o->angle += 0x200;
        o->vy += o->accel;
        if (o->angle >= 0x8000) {
            a->unk_68 += 1;
        }
    } else if (a->unk_68 == 2 && a->p.culled != 0) {
        return 1;
    }
    o->y += DAT_8c200df4;
    hop_place(work);
    return 0;
}

/* 8C0AF274: makes an hop part from the record (family A, extra 0x24): step hop_step, velocity z 0; its room: the record's
   place, its swing radius (+0x18), its climb (+0x1C) and its top (+0x20), its height 0 and its angle 0; placed */
void hop_make(Sint32 *spec)
{
    Float *f = (Float *)spec;
    PartA *a = part_a_make(spec, 0x24);
    HopFx *o;

    if (a != 0) {
        a->step = hop_step;
        a->p.vel.z = 0.0f;
        o = a->extra;
        o->x = f[0];
        o->y = f[1];
        o->z = f[2];
        o->h = 0.0f;
        o->angle = 0;
        o->rx = f[6];
        o->vy = f[7];
        o->top = f[8];
        hop_place(a);
    }
}

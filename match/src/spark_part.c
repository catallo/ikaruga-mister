/* spark_part.c: the sparks of a burst, and a turned shot. A spark (spark_make) is a family B part made from an init
   record with a 2-byte room: it is thrown sideways at a speed, its step (spark_step) holds it, slows it, then pulls it
   toward the middle until it is culled. spark_side_make puts one out at one of four sides. The turned shot
   (part_b_shot_make) is a family B part whose draw is turned about Z (part_b_turned_draw) and whose place goes round
   on an orbit (8C0A867C) from its record. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "spark_part.h"

extern void FUN_8c0a867c(void *part, Float r);  /* 8C0A867C: arc_place (arc_part.c), puts a part on its orbit at radius r/* in the definition's order: on the SH-4 the floats travel apart, so the order did not show; natively it does */
extern Sint32 FUN_8c0a8b1c(void *work);         /* 8C0A8B1C: the turned shot's step (another file; not named yet) */

/* 8C0A8C5C: a turned shot's draw: its matrix pushed, unit, turned about Z by -90 degrees (0xFFFFC000), the family B
   part's draw (part_b_draw), then the matrix popped */
void part_b_turned_draw(void *work)
{
    njPushMatrixEx();
    njUnitMatrix(0);
    njRotateZ(0, 0xFFFFC000);
    part_b_draw(work);
    njPopMatrixEx();
}

/* 8C0A8CAC: makes a turned shot from the record src (x, y, z at 0, 4, 8; speed at 0x18; the angle bytes at 0x39 to
   0x3D): a family B part with the turned draw, step 8C0A8B1C and a 0x30-byte room holding its place (the orbit's
   centre), its speed + 40 and speed, its angles (the second from bytes 0x39 and 0x3A, the third, negated when 0x3D
   is set, from 0x3B and 0x3C). It is put on its orbit at 0.75, then its velocity is 0. Returns the part or 0 */
PartB *part_b_shot_make(Uint8 *src)
{
    PartB *b = part_b_make((Sint32 *)src, 0x30);
    ShotExtra *x;

    if (b != 0) {
        ((Task *)b - 1)->draw = part_b_turned_draw;
        b->step = FUN_8c0a8b1c;
        x = b->extra;
        x->home.x = *(Float *)(src + 0);
        x->home.y = *(Float *)(src + 4);
        x->home.z = *(Float *)(src + 8);
        x->speed = *(Float *)(src + 0x18);
        x->r_base = x->speed + 40.0f;
        x->unk_24 = 0;
        x->turn_a = 0;
        x->a1c = ((Uint32)src[0x39] << 8) | src[0x3A];
        x->a20 = ((Uint16)src[0x3B] << 8) | src[0x3C];
        if (src[0x3D] != 0) {
            x->a20 = -x->a20;
        }
        FUN_8c0a867c(b, 0.75f);
        b->p.vel.x = 0.0f;
        b->p.vel.y = 0.0f;
        b->p.vel.z = 0.0f;
    }
    return b;
}

/* 8C0A8F80: a spark's step. Its place moves by its speed. Its state: 0 waits until its timer (the room's u16) is past
   75, then 1 slows its sideways speed (x0.8) until the timer is past 240, then 2 pulls it toward the middle by 0.01 a
   frame while its speed is under 0.2 (away from the middle, it is pushed back). In state 2 it ends (returns 1) when the
   part is culled. The timer goes on a frame. Returns 0 otherwise */
Sint32 spark_step(void *work)
{
    PartB *b = work;
    Uint16 *timer = (Uint16 *)b->extra;

    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    if (b->unk_68 == 0) {
        if (*timer > 75) {
            *timer = 0;
            b->unk_68 = b->unk_68 + 1;
        }
    } else if (b->unk_68 == 1) {
        b->p.vel.x = b->p.vel.x * 0.8f;
        if (*timer > 240) {
            b->unk_68 = b->unk_68 + 1;
        }
    } else if (b->unk_68 == 2) {
        if (b->p.pos.x > 0.0f) {
            if (0.2f > b->p.vel.x) {
                b->p.vel.x = b->p.vel.x + 0.01f;
            }
        } else {
            if (b->p.vel.x > -0.2f) {
                b->p.vel.x = b->p.vel.x - 0.01f;
            }
        }
        if (b->p.culled != 0) {
            return 1;
        }
    }
    *timer = *timer + 1;
    return 0;
}

/* 8C0A9050: makes a spark from its place (x, y) and its sideways speed vx: a family B part from an init record
   (x, y, 0 and the flags' bit 0 at its byte 0x38, room 2), its step spark_step, its vertical speed -0.1 (0 when the
   flags have 0x80), its timer 0. Returns the part or 0 */
PartB *spark_make(Uint8 flags, Float y, Float x, Float vx)
{
    Uint32 rec[16];
    Uint8 *rb = (Uint8 *)rec;
    PartB *b;

    *(Float *)&rec[0] = x;
    *(Float *)&rec[1] = y;
    *(Float *)&rec[2] = 0.0f;
    rec[3] = 0;
    rec[4] = 0;
    rec[5] = 0;
    rb[0x38] = flags & 1;
    b = part_b_make((Sint32 *)rec, 2);
    if (b != 0) {
        b->step = spark_step;
        b->p.vel.x = vx;
        if ((flags & 0x80) == 0) {
            b->p.vel.y = -0.1f;
        } else {
            b->p.vel.y = 0.0f;
        }
        b->p.vel.z = 0.0f;
        *(Uint16 *)b->extra = 0;
    }
    return b;
}

/* 8C0A90E4: a spark at one of four sides (side 0: x -34, 1: 34, 2: -40, 3: 40), its sideways speed toward the middle
   (0.1875, or -0.1875 on the right), at height y: spark_make */
void spark_side_make(Uint8 side, Uint8 flags, Float y)
{
    Float x;
    Float vx;

    switch (side) {
    case 0:
        x = -34.0f;
        break;
    case 1:
        x = 34.0f;
        break;
    case 2:
        x = -40.0f;
        break;
    case 3:
        x = 40.0f;
        break;
    }
    if (x > 0.0f) {
        vx = -0.1875f;
    } else {
        vx = 0.1875f;
    }
    spark_make(flags, y, x, vx);
}

/* 8C0A9144: a spark from an init record: its x, y and speed (0, 4 and 0x18) and its flags (byte 0x38) */
PartB *spark_rec_make(Uint8 *rec)
{
    return spark_make(rec[0x38], *(Float *)(rec + 4), *(Float *)rec, *(Float *)(rec + 0x18));
}

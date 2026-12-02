/* fall_spark.c: a falling spark (family C part, part_c_make): made from a spec with its speed (x and y), and its extra a
   float: while it is below 0 its speed x gains that float each frame and its rot_z gains 256 times the speed x. Each frame
   it moves by its speed; it ends (fall_spark_step returns 1) once it is low and culled. */
#include "sdk.h"
#include "part.h"

/* 8C0BFE28: a falling spark's step: when its height is under 30 and it is culled it ends (returns 1). Else, when its height
   is under 0, its speed x gains its extra float and its rot_z (an integer) gains 256 times the speed x. Then it moves by
   its speed */
Sint32 fall_spark_step(void *work)
{
    PartC *s = work;
    Float *ex = s->extra;

    if (30.0f > s->p.pos.y && s->p.culled != 0) {
        return 1;
    }
    if (0.0f > s->p.pos.y) {
        s->p.vel.x = s->p.vel.x + ex[0];
        s->p.rot_z = (Angle)((Float)s->p.rot_z + s->p.vel.x * 256.0f);
    }
    s->p.pos.x = s->p.pos.x + s->p.vel.x;
    s->p.pos.y = s->p.pos.y + s->p.vel.y;
    return 0;
}

/* 8C0BFE98: makes a falling spark (part_c_make, room 4) from the spec: its speed x and y from the spec's floats at +0x18 and
   +0x1C, speed z 0, its step fall_spark_step and its extra the spec's float at +0x20. Returns it or 0 */
PartC *fall_spark_make(Uint8 *spec)
{
    PartC *s;
    Float *ex;

    s = part_c_make((Sint32 *)spec, 4);
    if (s != 0) {
        s->p.vel.x = *(Float *)(spec + 0x18);
        s->p.vel.y = *(Float *)(spec + 0x1C);
        s->p.vel.z = 0.0f;
        s->step = fall_spark_step;
        ex = s->extra;
        ex[0] = *(Float *)(spec + 0x20);
    }
    return s;
}

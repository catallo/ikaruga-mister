/* ring_fall.c: a falling ring of six parts. ring_make makes six family B parts (part_b_make, extra 0x14) from the record's
   place, each at its angle round the ring's centre (0x2AAA apart) with its wobble phase 0 or 0x4000 by its parity. Each
   part's step (ring_step) lets the centre fall by DAT_8c200df4, turns its angle and wobble, and places it (ring_place);
   it is hittable while the centre is under 40, and ends when the centre is below -47.5 and the part is culled. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "ikmath.h"
#include "area_burst.h"
#include "ring_fall.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the fall a frame (not named yet) */
extern Uint8 DAT_8c174e18;              /* 8C174E18: the stage setting */
extern Uint32 rand16(void);             /* 8C079530 */

/* the record copy a ring is made from: 0x40 bytes, the record of part_make with its team byte at 0x38 */
typedef struct RingRec {
    Sint32 w[16];
} RingRec;

/* 8C0AEC7C: places a ring part: its velocity is its last move; its place is the centre plus the point at its angle, at
   the width 7.5 * cos(wobble) (made positive) */
void ring_place(void *work)
{
    PartB *w = work;
    RingFx *o = w->extra;
    NJS_POINT3 pt;
    Float len;

    njPushMatrixEx();
    njUnitMatrix(0);
    len = njCos(o->wobble) * 7.5f;
    if (0.0f > len) {
        len = -len;
    }
    polar_point(len, o->angle, &pt);
    njPopMatrixEx();
    w->p.vel.x = w->p.pos.x;
    w->p.vel.y = w->p.pos.y;
    w->p.pos.x = o->x + pt.x;
    w->p.pos.y = o->y + pt.y;
    w->p.vel.x = w->p.pos.x - w->p.vel.x;
    w->p.vel.y = w->p.pos.y - w->p.vel.y;
}

/* 8C0AED1C: a ring part's step: it ends (1) once its centre is below -47.5 and it is culled; else the centre falls by
   DAT_8c200df4, the part is hittable only while the centre is under 40 (its 0x80 bit clear), its angle turns by 0x1C0
   and its wobble by 0x80, it is placed, and its area_burst_step runs */
Sint32 ring_step(void *work)
{
    PartB *w = work;
    RingFx *o = w->extra;

    if (-47.5f > o->y && w->p.culled != 0) {
        task_end(work);
        return 1;
    }
    o->y += DAT_8c200df4;
    if (o->y < 40.0f) {
        w->p.hit.kind &= 0xFF7F;
    }
    o->angle += 0x1C0;
    o->wobble += 0x80;
    ring_place(work);
    return area_burst_step(work);
}

/* 8C0AEDC0: makes a ring from the record src: nothing unless its byte +0x3F is 0 or the stage setting is not 0. Six
   ring parts (part_b_make, extra 0x14): each gets the record with its team byte (+0x38) its parity xor the record's
   byte, its step ring_step, hittable off (kind 0x80), its velocity z 0, the record's centre, its angle (the record's
   +0x10 when its byte +0x39 is set, else rand16), then 0x2AAA more per part, and its wobble 0 or 0x4000 by parity;
   placed by ring_place */
void ring_make(Sint32 *src)
{
    RingRec rec;
    Float *f = (Float *)&rec;
    Uint8 *b = (Uint8 *)&rec;
    Uint8 n = 0;
    Sint32 angle;
    PartB *p;
    RingFx *o;

    if (*((Uint8 *)src + 0x3F) != 0 && DAT_8c174e18 == 0) {
        return;
    }
    if (*((Uint8 *)src + 0x39) == 0) {
        angle = rand16();
    } else {
        angle = src[4];
    }
    rec = *(RingRec *)src;
    do {
        b[0x38] = (n & 1) ^ *((Uint8 *)src + 0x38);
        p = part_b_make((Sint32 *)&rec, 0x14);
        if (p != 0) {
            p->step = ring_step;
            p->p.hit.kind |= 0x80;
            p->p.vel.z = 0.0f;
            o = p->extra;
            o->angle = angle;
            o->wobble = (n & 1) << 14;
            o->x = f[0];
            o->y = f[1];
            o->z = f[2];
            ring_place(p);
        }
        n++;
        angle += 0x2AAA;
    } while (n < 6);
}

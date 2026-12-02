/* sway_grid.c: a grid of swaying parts. sway_grid_make makes nine family B parts (part_b_make, extra 0x24) in a 3 by 3
   grid of offsets -5, 0, 5 about the record's place, each with its phase 0xC000. Each part's step (sway_step) lets its
   centre rise by DAT_8c200df4 and its phase turn by 0x200; once the centre is above the gate it lifts its z from its
   start down to 0 (sway_place keeps it on its ellipse, the radii scaled 1.25 + 0.5 sin(phase)); when culled it ends. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "area_burst.h"
#include "sway_grid.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the rise a frame (not named yet) */

/* 8C0AEEEC: places a sway part on its ellipse: its velocity is its last move; the scale is 1.25 + 0.5 * sin(phase);
   its place is the centre plus the radii times the scale, its z the centre's */
void sway_place(void *work)
{
    PartB *w = work;
    SwayFx *o = w->extra;
    Float k;

    w->p.vel.x = w->p.pos.x;
    w->p.vel.y = w->p.pos.y;
    k = njSin(o->phase) * 0.5f + 1.25f;
    w->p.pos.x = o->rx * k + o->x;
    w->p.pos.y = o->ry * k + o->y;
    w->p.pos.z = o->z;
    w->p.vel.x = w->p.pos.x - w->p.vel.x;
    w->p.vel.y = w->p.pos.y - w->p.vel.y;
}

/* 8C0AEF80: a sway part's step. Its centre rises and its phase turns, and it is placed. Its state (unk_68): 0 waits until
   the centre is above the gate, then keeps its z as the lift and starts the lift's angle at 0 (state 1); 1 lifts its z
   to lift * (1 - sin(lift_angle)) with the angle up by 0x80, and at 0x4000 sets z 0 (state 2); 2 ends (1) once culled,
   else area_burst_step */
Sint32 sway_step(void *work)
{
    PartB *w = work;
    SwayFx *o = w->extra;
    Float s;

    o->y += DAT_8c200df4;
    o->phase += 0x200;
    sway_place(work);
    if (w->unk_68 == 0) {
        if (o->gate > o->y) {
            o->lift = o->z;
            o->lift_angle = 0;
            w->unk_68 += 1;
        }
    } else if (w->unk_68 == 1) {
        o->lift_angle += 0x80;
        if (0x4000 > o->lift_angle) {
            s = njSin(o->lift_angle);
            o->z = o->lift * (1.0f - s);
        } else {
            o->z = 0.0f;
            w->unk_68 += 1;
        }
    } else if (w->unk_68 == 2) {
        if (w->p.culled == 0) {
            return area_burst_step(work);
        }
        return 1;
    }
    return 0;
}

/* 8C0AF05C: makes the grid of nine sway parts (part_b_make, step sway_step, extra 0x24) from the record: each centre is
   the record's x, y, z, its radii the offsets (x by row, y by column), its gate the record's +0x18, its phase 0xC000,
   its velocity 0; each is placed by sway_place */
void sway_grid_make(Sint32 *spec)
{
    Float *f = (Float *)spec;
    Uint8 i = 0;
    Uint8 j;
    Sint32 ox = -5;
    Sint32 oy;
    PartB *p;
    SwayFx *o;

    do {
        oy = -5;
        j = 0;
        do {
            p = part_b_make(spec, 0x24);
            if (p != 0) {
                p->step = sway_step;
                p->p.vel.z = 0.0f;
                p->p.vel.y = 0.0f;
                p->p.vel.x = 0.0f;
                o = p->extra;
                o->x = f[0];
                o->y = f[1];
                o->z = f[2];
                o->rx = (Float)ox;
                o->ry = (Float)oy;
                o->gate = f[6];
                o->phase = 0xC000;
                sway_place(p);
            }
            j++;
            oy += 5;
        } while (j < 3);
        i++;
        ox += 5;
    } while (i < 3);
}

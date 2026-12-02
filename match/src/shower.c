/* shower.c: the showers, parts that fall from a record. shower_make makes one (part_b_make, step shower_step) from the
   record's place and its speed; shower_grid_make makes six rows of three from the record's place, each row's x and
   each column's y apart, with the team byte set by the row and column (or by the stage setting). */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "area_burst.h"
#include "shower.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the speed added to a shower's start (not named yet) */
extern Uint8 DAT_8c174e18;              /* 8C174E18: the stage setting (0 to 2) */

/* the record a shower is made from: the 0x40 bytes the caller gives (part_make's 0x3C init record, its team byte at 0x38) */
typedef struct SpecCopy {
    Sint32 w[16];
} SpecCopy;

/* 8C0AEBDC: a shower's step: it goes by its velocity; it ends (1) once it is below 0 with its culled byte set; else
   its area_burst_step (the burst in an area) */
Sint32 shower_step(void *work)
{
    PartB *w = work;

    if (0.0f > w->p.pos.y && w->p.culled != 0) {
        task_end(work);
        return 1;
    }
    w->p.pos.x += w->p.vel.x;
    w->p.pos.y += w->p.vel.y;
    return area_burst_step(work);
}

/* 8C0AEC30: makes a shower from the record: a family B part (no room) with step shower_step, its velocity x from the
   record's +0x18, y its +0x1C plus DAT_8c200df4, z 0 */
void shower_make(Sint32 *spec)
{
    Float *f = (Float *)spec;
    PartB *w = part_b_make(spec, 0);

    if (w != 0) {
        w->step = shower_step;
        w->p.vel.x = f[6];
        w->p.vel.y = f[7] + DAT_8c200df4;
        w->p.vel.z = 0.0f;
    }
}

/* 8C0AF2F8: the shower grid: six rows of three showers made from the record (its x and y the first place): row i at
   x + 6.75 * i - 16.875, column j at y + 8 * j; the record's team byte (+0x38) is column bit 0 xor (row 3 to 5) with
   the stage setting 0, else (row + column + 1) bit 0 */
void shower_grid_make(Sint32 *spec)
{
    Sint32 rec[16];
    Uint8 *b = (Uint8 *)rec;
    Float *f = (Float *)rec;
    Float x0 = ((Float *)spec)[0];
    Float y0 = ((Float *)spec)[1];
    Uint8 i = 0;
    Uint8 j;
    Sint32 m;

    *(SpecCopy *)rec = *(SpecCopy *)spec;
    do {
        m = i % 6;
        j = 0;
        do {
            if (DAT_8c174e18 == 0) {
                b[0x38] = (j & 1) ^ (m >= 3);
            } else {
                b[0x38] = (i + j + 1) & 1;
            }
            f[0] = (x0 + (Float)i * 6.75f) - 16.875f;
            f[1] = y0 + (Float)j * 8.0f;
            shower_make(rec);
            j++;
        } while (j < 3);
        i++;
    } while (i < 6);
}

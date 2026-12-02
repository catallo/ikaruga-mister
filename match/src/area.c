/* area.c: the hit areas: a convex outline with its box, and the list a shot's probe is tested against */
#include "sdk.h"
#include "area.h"

extern void FUN_8c08afa8(Area *a);       /* 8C08AFA8: the box of an area (area_bounds) */

/* 8C08B020: turns an area's vertices by angle (njSin, njCos) into its own points, then works out its box */
void area_rotate(Area *a, Float *src, Sint32 angle)
{
    Float s;
    Float c;
    Uint8 i;
    Uint8 n;
    Float *dst;
    Float x;
    Float y;

    dst = a->verts;
    s = njSin(angle);
    c = njCos(angle);
    n = (Uint8)a->count;
    i = 0;
    if (n != 0) {
        do {
            x = src[0];
            y = src[1];
            i++;
            dst[0] = c * x - s * y;
            dst[1] = s * x + c * y;
            src += 2;
            dst += 2;
        } while (i < n);
    }
    FUN_8c08afa8(a);
}

/* 8C08B0A4: adds an area to the list, at pos (the place it is relative to) */
void area_add(Float *pos, Area *a)
{
    Uint32 i;

    i = area_count;
    area_entries[i].pos[0] = pos[0];
    area_entries[i].pos[1] = pos[1];
    area_entries[i].area = a;
    area_count = area_count + 1;
}

/* 8C08B0DC: 1 when the point pt (relative to origin) is inside the area's outline, else 0; the answer is inverted
   when the area's flags bit 0 is set. The box is tested first, then each edge (a point to the right of an edge is
   outside), then the closing edge. */
Uint32 area_test(Area *a, Float *origin, Float *pt)
{
    Uint32 inside;
    Uint32 i;
    Uint32 n;
    Float *v;
    Float dx;
    Float dy;
    Float cross;

    inside = 0;
    v = a->verts;
    n = a->count;
    dx = pt[0] - origin[0];
    dy = pt[1] - origin[1];
    if (a->xmin <= dx && dx <= a->xmax && a->ymin <= dy && dy <= a->ymax) {
        for (i = 0; (Uint8)i < n - 1; i++) {
            cross = (dx - v[2 * i + 2]) * (v[2 * i + 3] - v[2 * i + 1]) -
                    (dy - v[2 * i + 3]) * (v[2 * i + 2] - v[2 * i]);
            if (cross > 0.0f) {
                goto done;
            }
        }
        cross = (dx - v[0]) * (v[1] - v[2 * n - 1]) - (dy - v[1]) * (v[0] - v[2 * n - 2]);
        if (cross <= 0.0f) {
            inside = 1;
        }
    }
done:
    if (a->flags & 1) {
        inside ^= 1;
    }
    return inside;
}

/* 8C08B1E4: tests the point against the list: the first area it is in gives its answer (1), else 0 */
Sint32 area_probe(Float *pt)
{
    Sint32 r;
    Uint32 i;

    for (i = 0; (Uint8)i < area_count; i++) {
        r = area_test(area_entries[i].area, area_entries[i].pos, pt);
        if (r > 0) {
            return r;
        }
    }
    return 0;
}

/* 8C08B23C: empties the list of areas */
void area_clear(void)
{
    area_count = 0;
}

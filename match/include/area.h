/* area.h: the hit areas (match/src/area.c): a convex outline of points, with its box, that a probe point is tested
   against. The areas in use are kept in a list (area_entries), each with the place it is relative to. */
#ifndef AREA_H
#define AREA_H

#include "sdk.h"

/* an area's work: 0x18 bytes, made by the stage (area_init, 8C08B00C) */
typedef struct Area {
    Uint16 flags;                   /* +0x00: bit 0 inverts what area_test answers */
    Uint16 count;                   /* +0x02: the vertices */
    Float xmin, ymin, xmax, ymax;   /* +0x04: the box round the vertices (area_bounds) */
    Float *verts;                   /* +0x14: count pairs of floats (x, y), relative to the area's place */
} Area;

/* an entry of the list of areas a probe is tested against: 12 bytes */
typedef struct AreaEntry {
    Float pos[2];                   /* +0x00: the place the area is relative to */
    Area *area;                     /* +0x08 */
} AreaEntry;

extern AreaEntry area_entries[];    /* 8C1FF7D8: 255 entries at most */
extern Uint8 area_count;            /* 8C1FFDD8: how many are in use */

void area_rotate(Area *a, Float *src, Sint32 angle);
Uint32 area_test(Area *a, Float *origin, Float *pt);
Sint32 area_probe(Float *pt);
void area_add(Float *pos, Area *a);
void area_clear(void);

#endif

/* bar.h: a bar (match/src/bar.c): its work (bar_update, five slots with their top and bottom points), the init record
   of each part that runs along it (BarSpec), and the part's own extra room (BarPartExtra) */
#ifndef BAR_H
#define BAR_H

#include "sdk.h"
#include "part.h"

/* the bar's work (0x58 bytes after its task header; the header's dying byte is at +1 of it) */
typedef struct Bar {
    Float top[5];                   /* +0x00: each slot's top point: 50 at each frame's start; a part going down lowers it */
    Float bot[5];                   /* +0x14: each slot's bottom point: -50 at the start; a part going up raises it */
    Float top_ext[5];               /* +0x28: last frame's top less 2.5: the edge a part going up is tested against */
    Float bot_ext[5];               /* +0x3C: last frame's bottom plus 2.5: the edge a part going down is tested against */
    Uint8 state;                    /* +0x50: 0 starts (the points are set), 1 spawns parts, 2 ends after 400 frames */
    Uint8 flip;                     /* +0x51: counts the bursts (its low bit says which side the parts start on) */
    Sint16 wait;                    /* +0x52: frames until the next burst */
    Uint16 time;                    /* +0x54: frames since the state began */
} Bar;

/* the init record a bar's part is made from (part_c_make's src; 0x3A bytes read here) */
typedef struct BarSpec {
    Float pos[3];                   /* +0x00: its place: x (0, 9.5, -9.5, 4.75 or -4.75), y (42.5 or -42.5), z 0 */
    Float unk_0c;                   /* +0x0C: 0 */
    Sint32 unk_10;                  /* +0x10: 0 or 0x8000 (a half turn) */
    Float unk_14;                   /* +0x14: 0 */
    Float vy;                       /* +0x18: its speed up: 0.25 or -0.25 (the part's vel.y) */
    Uint8 unk_1c[0x1C];             /* +0x1C .. 0x37: not set by the bar */
    Uint8 side;                     /* +0x38: 1 or 0: which side of the burst it is on */
    Uint8 slot;                     /* +0x39: the bar's slot it runs in (0 to 4) */
} BarSpec;

/* the part's extra room (PartC.extra, 8 bytes) */
typedef struct BarPartExtra {
    Uint8 slot;                     /* +0x00: the slot (0 to 4) */
    Uint8 unk_01;
    Uint16 unk_02;                  /* +0x02: 0 */
    Bar *bar;                       /* +0x04: the bar it runs along */
} BarPartExtra;

void bar_update(void *work);                    /* 8C0B224C */
void bar_make(void);                            /* 8C0B2558 */
PartC *bar_part_make(BarSpec *s, Bar *bar);     /* 8C0B21EC */
Sint32 bar_part_update(void *work);             /* 8C0B208C */

#endif

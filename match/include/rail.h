/* rail.h: a piece that runs along a rail (match/src/rail.c): a path of points (RailPoint, from the stage's data) that
   it moves along, pausing at each corner, with four slots at its own place that fire beams (lbeam_make) when their
   gate is open and their point is outside the areas. Made by rail_make (task rail_update, draw rail_draw, work 0xDC,
   list 1) from a RailSpec; a probe task (rail_probe_make) tests its slots' points each frame. */
#ifndef RAIL_H
#define RAIL_H

#include "sdk.h"
#include "collide.h"

/* a point of a rail's path: 16 bytes. The path's lengths are worked out by rail_path_set; the first point's cum
   is the data's */
typedef struct RailPoint {
    Float cum;                      /* +0x00: the length of the path up to this point */
    Float seg;                      /* +0x04: the length of the segment from this point to the next (|dx| + |dy|) */
    Float x;                        /* +0x08 */
    Float y;                        /* +0x0C */
} RailPoint;

/* the spec a rail is made from (the stage's data, 0x3C bytes) */
typedef struct RailSpec {
    NJS_POINT3 pos;                 /* +0x00: the place (x, y, z) */
    Sint32 unk_0c;                  /* +0x0C: kept in the rail's +0xB8 */
    Sint32 spin;                    /* +0x10: the angle about Z (the rail's +0xBC) */
    Sint32 unk_14;                  /* +0x14: kept in the rail's +0xC0 */
    Uint8 pad_18[0x20];
    Uint8 kind;                     /* +0x38: 0 to 3: the path and the mover (rail_make) */
} RailSpec;

/* a rail's work: 0xDC bytes, with its task header before it */
typedef struct Rail {
    Uint8 phase;                    /* +0x00: the mover's phase (0 when made; each mover's own steps) */
    Uint8 model;                    /* +0x01: the model draw's result (rail_draw) */
    Sint8 shot_port;                /* +0x02: the one-shot sound's port (-1 none) */
    Uint8 unk_03;
    Uint16 counter;                 /* +0x04: the mover's frame count (0 when made) */
    Uint8 pad_06[2];
    Float base[3];                  /* +0x08: the place the path is laid from (y drifts down a frame) */
    Uint8 timer;                    /* +0x14: frames to wait before moving on (15 at each corner) */
    Uint8 gate[4];                  /* +0x15: the slots' gates (0 when made; set by the mover) */
    Uint8 probe[4];                 /* +0x19: 1 while a slot's point is outside the areas (rail_probe_update) */
    Uint8 slot[4];                  /* +0x1D: 1 when made; 0x80 armed; 0 once it has fired (until its gate and probe clear) */
    Uint8 pad_21[3];
    NJS_POINT3 fire[4];             /* +0x24: the places the beams start from (rail_points) */
    NJS_POINT3 hit[4];              /* +0x54: the points the probe tests (rail_points) */
    Sint32 angle[4];                /* +0x84: the slots' angles (rail_points) */
    Uint8 count;                    /* +0x94: the path's points */
    Uint8 pad_95[3];
    Float speed_max;                /* +0x98: the most the speed is raised to (by the mover) */
    Float speed;                    /* +0x9C: how far along the path it moves a frame */
    Float dist;                     /* +0xA0: how far along the path it is */
    RailPoint *path;                /* +0xA4 */
    Sint32 (*step)(void *work);     /* +0xA8: the mover, called each frame: not 0 ends the rail */
    NJS_POINT3 pos;                 /* +0xAC: its place (rail_advance) */
    Sint32 unk_b8;                  /* +0xB8: from the spec */
    Sint32 spin;                    /* +0xBC: its angle about Z (rail_points) */
    Sint32 unk_c0;                  /* +0xC0: from the spec */
    HitBox box;                     /* +0xC4: the area's box (8 points): area_add gives it its place */
} Rail;

/* the countdown task that plays the rail's one-shot sound when its beam fires (work 8, list 3) */
typedef struct RailZap {
    Rail *rail;                     /* +0x00 */
    Sint16 frames;                  /* +0x04: counts down; the sound plays when it reaches 0 */
} RailZap;

void rail_probe_update(void *work);                 /* 8C0AF408 */
void rail_probe_make(Rail *w);                      /* 8C0AF464 */
void rail_path_set(Rail *w, RailPoint *path, Uint8 count);   /* 8C0AF48C */
void rail_points(Rail *w);                          /* 8C0AF538 */
void rail_advance(Rail *w);                         /* 8C0AF614 */
void rail_draw(void *work);                         /* 8C0AF768 */
void rail_zap_update(void *work);                   /* 8C0AF7EC */
void rail_zap_make(Rail *w, Sint16 frames);         /* 8C0AF858 */
void rail_update(void *work);                       /* 8C0AF88C */
Sint32 rail_mover_0(void *work);                    /* 8C0AFA70 */
Sint32 rail_mover_1(void *work);                    /* 8C0AFB24 */
Sint32 rail_mover_2(void *work);                    /* 8C0AFBD8 */
Sint32 rail_mover_3(void *work);                    /* 8C0AFD10 */
void rail_make(RailSpec *spec);                     /* 8C0AFE0C */

#endif

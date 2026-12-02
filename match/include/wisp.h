/* wisp.h: the wisps (match/src/wisp.c): a sprite that flies by its speed on list 4 (wisp_update), flickers in size
   as it is drawn (wisp_draw), and the routines that make one at a place with a speed (wisp_create), at an angle
   and a speed from the origin (wisp_aim and its three kinds). */
#ifndef WISP_H
#define WISP_H

#include "sdk.h"

/* a wisp's work: 0x68 bytes after the task header (wisp_create) */
typedef struct Wisp {
    Float x, y;                     /* +0x00: its place (x, y) */
    Float z;                        /* +0x08: its depth: 0 at creation; the draw takes it from the camera's distance */
    Float size;                     /* +0x0C: the create's position z, or 1.0005 when that is 0 */
    Float vel[3];                   /* +0x10: its speed: x and y are added to its place each frame */
    Float bound;                    /* +0x1C: 0 at creation: the margin added to the field's edges */
    Uint8 anim[0x40];               /* +0x20: made by FUN_8c08a394 (not named yet); byte +2 is the create's byte */
    Uint8 counter;                  /* +0x60: 0 at creation; up by 1 every other frame, 0 to 3: added to kind */
    Uint8 frame;                    /* +0x61: frames flown */
    Sint32 kind;                    /* +0x64: the sprite's kind (the create's first argument) */
} Wisp;

void wisp_update(void *work);
void wisp_draw(void *work);
Wisp *wisp_create(Sint32 kind, Uint32 p2, NJS_POINT3 *pos, Float *vel);
void wisp_aim(Float speed, Sint32 kind, Uint32 p2, NJS_POINT3 *pos, Sint32 ang);
void wisp_aim_a(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang);
void wisp_aim_b(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang);
void wisp_aim_c(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang);

#endif

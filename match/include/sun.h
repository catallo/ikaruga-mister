/* sun.h: the sun (match/src/sun.c): a task on list 4 (work 0x2C) whose place is turned by the camera each frame; its
   draw is a glow and a ring of ten rays from a table; its strength is stepped up and down by sun_step; a light fade */
#ifndef SUN_H
#define SUN_H

#include "sdk.h"

/* the sun's work: 0x2C bytes after the task header (sun_start) */
typedef struct Sun {
    Uint8 on;                       /* +0x00: 1 when made */
    Uint8 strength;                 /* +0x01: 0xFF when made; the rays' brightness (sun_step steps it) */
    Uint16 timer;                   /* +0x02: frames flown */
    Float dx, dy, dz;               /* +0x04, +0x08, +0x0C: the direction from the view: -x and -y (halved), z + 1 */
    Float len;                      /* +0x10: the length of the direction before it was halved (sun_draw ends at 0.6) */
    Sint32 ang_x, ang_y;            /* +0x14, +0x18: the sun's angles (turned by the camera's): sun_init sets them */
    Float pos[3];                   /* +0x1C: its place (njCalcPointEx of a point at the distance) */
    void (*callback)(void *work);   /* +0x28: run first thing each frame by sun_update (0: none) */
} Sun;

/* one ray of the sun, 0x14 bytes in the table DAT_8c0e71d4 (ten of them) */
typedef struct SunRay {
    Sint32 id;                      /* +0x00: the sprite id */
    Float k;                        /* +0x04: the scale of the sun's direction for the ray's place */
    Float v[2];                     /* +0x08, +0x0C: the scale of the ray's size, by the length factor */
    Uint8 flag;                     /* +0x10: the sprite's flags, bits 16 to 23 */
    Uint8 r, g, b;                  /* +0x11, +0x12, +0x13: the colour */
} SunRay;

void sun_update(void *work);
void sun_draw(void *work);
void sun_init(void *work);
void sun_step(void *work);
void sun_start(void (*init)(void *work), void (*step)(void *work));
void sun_start_default(void);
void light_sunset_fade(void);

#endif

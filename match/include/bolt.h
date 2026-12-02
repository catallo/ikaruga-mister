/* bolt.h: the emitted bolts (match/src/bolt.c): a bolt task on list 4 that flies by its speed until it leaves the
   field or reaches an area edge, and the routines that make one (aimed by an angle, or fired at a given speed). */
#ifndef BOLT_H
#define BOLT_H

#include "sdk.h"

/* a bolt's work: 0x74 bytes after the task header (bolt_create) */
typedef struct Bolt {
    Float x, y;                     /* +0x00: its place */
    Float unk_08;                   /* +0x08: 0 at creation (not read) */
    Float size;                     /* +0x0C: the create's position z, or 1.0005 when that is 0 */
    Float vel[3];                   /* +0x10: its speed: x and y are added to its place each frame */
    Float bound;                    /* +0x1C: 0 at creation: the margin added to the field's edges */
    Uint8 anim[0x40];               /* +0x20: made by FUN_8c08a394 (not named yet): byte +3 must be 0 to fly, short +8
                                       not 0 */
    Uint8 counter;                  /* +0x60: 0 at creation; up by 1 every other frame, and 0 to 3 */
    Uint8 frame;                    /* +0x61: frames flown */
    Sint32 param6;                  /* +0x64: the create's last argument */
    Sint32 kind;                    /* +0x68: the sprite's kind (the create's first argument) */
    Uint32 flags;                   /* +0x6C: 0 or 2 by sub, bit 16 when the byte at +0x22 is even, 0x800000 */
    Sint32 sub;                     /* +0x70: the create's second argument (0: none) */
} Bolt;

void bolt_update(void *work);
Bolt *bolt_create(Uint32 kind, Uint32 sub, Uint32 p3, NJS_POINT3 *pos, Float *vel, Sint32 param6);
void bolt_aim(Float speed, Uint32 kind, Uint32 sub, Uint32 p3, NJS_POINT3 *pos, Sint32 ang);
void bolt_aim_a(Float speed, Uint32 p3, NJS_POINT3 *pos, Sint32 ang);
void bolt_fire(Uint32 p1, NJS_POINT3 *pos, Float *vel, Sint32 p4);
void bolt_aim_b(Float speed, Uint32 p3, NJS_POINT3 *pos, Sint32 ang);
void bolt_aim_c(Float speed, Uint32 p3, NJS_POINT3 *pos, Sint32 ang);

#endif

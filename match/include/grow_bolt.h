/* grow_bolt.h: a bolt that grows (match/src/grow_bolt.c): its work is a bolt's (0x74 bytes, list 4), with its speed,
   its counter and frame, its param6 a halfword, made by grow_bolt_make; its update (8C0C9F54) is not written here. */
#ifndef GROW_BOLT_H
#define GROW_BOLT_H

#include "sdk.h"

/* a grow bolt's work (0x74 bytes, its task header before it) */
typedef struct GrowBolt {
    Float x, y;                     /* +0x00: its place (the make's pos) */
    Float unk_08;                   /* +0x08: 0 at make */
    Float size;                     /* +0x0C: set by its update (1.0002 or 1.0003): not set at make */
    Float vel[3];                   /* +0x10: its speed: x and y are added to its place each frame; z 0 at make */
    Float bound;                    /* +0x1C: 0 at make: the margin of the field's edges */
    Uint8 anim[0x40];               /* +0x20: its hit object (obj_init: the team, hp 1, power 1) */
    Uint8 counter;                  /* +0x60: 0 to 7 at make (rand16 & 7) */
    Uint8 frame;                    /* +0x61: 0xFF at make (not yet drawn with its angle) */
    Uint16 unk_62;                  /* +0x62: 0 at make */
    Uint16 param6;                  /* +0x64: the make's last argument */
    Uint16 unk_66;                  /* +0x66: not set (the game leaves it) */
    Sint32 kind;                    /* +0x68: the sprite's kind (the make's fourth argument) */
    Uint32 flags;                   /* +0x6C: 0x20800000 or 0x20A00000 by the team side bit (+0x22) */
    Float sub;                      /* +0x70: the sprite's number, set by its update */
} GrowBolt;

GrowBolt *grow_bolt_make(Uint32 team, NJS_POINT2 *pos, Uint16 param6, Sint32 kind);

#endif

/* object.h: an object made of parts (match/src/object.c): each part is a model at a place, turned and scaled;
   and the hit object's bounds of parts (collide.h's HitObj), made and placed for the hit test */
#ifndef OBJECT_H
#define OBJECT_H

#include "sdk.h"
#include "collide.h"

/* a part: 0x28 bytes, in an array of n */
typedef struct ObjPart {
    Uint32 model;                   /* +0x00 a model id (bank << 16 | model) */
    NJS_VECTOR pos;                 /* +0x04: its place in the object */
    Sint32 rot[3];                  /* +0x10: X, Y, Z in degrees (turned Y, X, Z) */
    NJS_VECTOR scale;               /* +0x1C */
} ObjPart;

void obj_draw_parts(ObjPart *parts, Uint32 n);
Sint32 obj_in_view(Float *box);
void obj_bounds(HitBounds *b);
void obj_init(HitObj *o, Uint8 team, Uint16 hp, Uint16 power, HitPart *parts1, HitPart *parts2);
void obj_make(void *work, HitObj *o, Uint8 team, Uint16 hp, Uint16 power, HitPart *parts1, HitPart *parts2);
void obj_part_places(HitBounds *b, HitPlaces *out);
Uint8 obj_places(Sint32 kind, HitBounds *b, HitPlaces *out);

#endif

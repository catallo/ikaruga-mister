/* satellite.h: a satellite part that rides round its parent (match/src/satellite.c) */
#ifndef SATELLITE_H
#define SATELLITE_H

#include "sdk.h"

typedef struct SatParent {
    Uint8 unk_00[0x18];
    Sint32 angle;                   /* +0x18: the parent's angle (added to the satellite's own) */
    Uint8 unk_1C[4];
    Float scale;                    /* +0x20: the radius of the satellite's circle */
    Uint8 unk_24[0x1C];
    NJS_POINT3 pos;                 /* +0x40: the parent's place */
} SatParent;

typedef struct Satellite {
    Uint32 unk_00;
    NJS_POINT3 pos;                 /* +0x04: its place (set from the parent's, then moved round it) */
    Uint8 unk_10[0x59];
    Uint8 motion;                   /* +0x69: its motion's number: the angle is this << 14 */
    Uint8 unk_6A[0x12];
    SatParent *parent;              /* +0x7C */
} Satellite;

void satellite_place(Satellite *s);     /* 8C0AD754 */

#endif

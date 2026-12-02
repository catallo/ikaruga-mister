/* wave_fx.h: a wave: a ring of quads that spreads out (its radii grow and shrink), with its vertices rebuilt each
   frame (match/src/wave_fx.c). Its work is 0x68 bytes, list 4; it is made from a spec (WaveSpec). */
#ifndef WAVE_FX_H
#define WAVE_FX_H

#include "sdk.h"

/* what a wave is made from (the caller's block): the pointers and numbers wave_create copies */
typedef struct WaveSpec {
    Float *pos;                     /* +0x00: the place (3 floats): +0x14 of the wave */
    Sint32 *rot;                    /* +0x04: the angles (3, Angle words): +0x20 */
    Float *scale;                   /* +0x08: the scale (2): +0x2C */
    Float *factor;                  /* +0x0C: the factors (2): +0x38: the scale is multiplied by them a frame */
    Uint32 r1, dr1;                 /* +0x10, +0x14: the inner radius and its change a frame (+0x40, +0x44): floats */
    Uint32 r2, dr2;                 /* +0x18, +0x1C: the outer radius and its change (+0x4C, +0x50) */
    Uint32 v, dv;                   /* +0x20, +0x24: the texture's v and its change a frame (+0x58, +0x5C) */
    Uint32 sprite;                  /* +0x28: the sprite flags (+0x60) */
    Uint8 flags;                    /* +0x2C: bit 0: the place is followed through a pointer (+0x10); bit 1 v on the
                                       other corner; bit 2 the place is translated (njTranslateEx) */
    Uint8 unk_2D;
    Uint16 step;                    /* +0x2E: the alpha's step (its low byte, signed) */
    Uint8 alpha;                    /* +0x30 */
    Uint8 unk_31;
    Uint16 duration;                /* +0x32: the frame the alpha starts to change */
} WaveSpec;

/* one vertex of the wave: x, y, z, u, v and a colour word (alpha << 24 | 0xFFFFFF) */
typedef struct WaveVtx {
    Float x, y, z, u, v;
    Uint32 colour;
} WaveVtx;

/* the wave: its work 0x68 bytes */
typedef struct Wave {
    Uint8 count;                    /* +0x00: the segments (a count of pairs of vertices) */
    Uint8 flags;                    /* +0x01 */
    Uint8 vtx_count;                /* +0x02: 2 * count + 2 */
    Uint8 alpha;                    /* +0x03 */
    Sint8 step;                     /* +0x04: the alpha's step a frame */
    Uint8 unk_05;
    Uint16 duration;                /* +0x06: the frame the alpha starts to change */
    Uint16 age;                     /* +0x08: the frames it has run */
    Uint8 unk_0A[2];
    Sint32 angle_step;              /* +0x0C: 0x10000 / count */
    Float *pos_ptr;                 /* +0x10: the followed place (flags bit 0) */
    Float pos[3];                   /* +0x14 */
    Sint32 rot[3];                  /* +0x20: angles (Angle words) */
    Float scale[2];                 /* +0x2C */
    Float unk_34;                   /* +0x34: 0 */
    Float factor[2];                /* +0x38 */
    Float r1;                       /* +0x40: the inner radius */
    Float dr1;                      /* +0x44 */
    Float unk_48;
    Float r2;                       /* +0x4C: the outer radius */
    Float dr2;                      /* +0x50 */
    Float unk_54;
    Float v;                        /* +0x58 */
    Float dv;                       /* +0x5C */
    Uint32 sprite;                  /* +0x60 */
    WaveVtx *verts;                 /* +0x64: syMalloc'd, (2 * count + 2) vertices */
} Wave;

void wave_update(void *work);
void wave_draw(void *work);
void wave_build(Wave *w);
void wave_end(void *work);
Wave *wave_create(WaveSpec *spec, Uint8 count);
void wave_spawn(Uint8 flags, Float *pos, Sint32 *rot, Uint8 count, Float scale, Float factor, Float radius);

#endif

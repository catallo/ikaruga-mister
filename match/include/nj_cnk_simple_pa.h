/* nj_cnk_simple_pa.h: what the Simple polygon routines' files (match/src/nj_cnk_simple_pa*.c) share. The screen vertices
   are the 32-byte entries of nj_cnk_simple.h (word 0 zn, 1 x, 2 y, 3 1/zn, 4 colour or intensity, 5 specular). */
#ifndef NJ_CNK_SIMPLE_PA_H
#define NJ_CNK_SIMPLE_PA_H

#include "nj_cnk_simple.h"

/* 8C04D638: the near clip of one triangle: ambient, the winding's sign, three entries, the store queue at out */
Uint32 *njCnkSimplePolygonNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out);

/* 8C04AE54, 8C049ED4's family: the diffuse-colour polygon's near clip: the winding's sign, three entries, the queue at out */
Uint32 *njCnkSimplePolygonD8NearClip(Float sign, Float *a, Float *b, Float *c, Uint32 *out);

/* the Db (double-sided) polygon's near clip, the same as njCnkSimplePolygonNearClip's arguments */
Uint32 *njCnkSimplePolygonDbNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out);

/* the outcode of the entry V: which side of the 640 by 480 screen it is past (1 left, 2 right, 4 above, 8 below); a vertex
   behind the viewer (1/zn < 0) is placed by the side of the screen's origin its x and y are */
#define SOUTCODE(C, V) { \
    if (0.0f > (V)[3]) { \
        if ((V)[1] > 0.0f) (C) = 1; else (C) = 2; \
        if ((V)[2] > 0.0f) (C) |= 4; else (C) |= 8; \
    } else { \
        (C) = 0; \
        if (0.0f > (V)[1]) (C) |= 1; \
        if ((V)[1] > 640.0f) (C) |= 2; \
        if (0.0f > (V)[2]) (C) |= 4; \
        if ((V)[2] > 480.0f) (C) |= 8; \
    } \
}

#endif

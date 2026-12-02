/* path.h: paths (match/src/path.c). A path is a list of keys, each 7 numbers (a position, angles and one more);
   between keys the numbers follow natural cubic splines over the distance travelled. */
#ifndef PATH_H
#define PATH_H

#include "sdk.h"

#define PATH_CHANNELS 7

typedef struct PathKey {            /* 0x20 bytes, in the game's data */
    Uint32 flags;                   /* bit c (1-0x40): channel c is a spline to the next key, else a line;
                                       0x80: the last key */
    Float v[PATH_CHANNELS];
} PathKey;

typedef struct PathCoef {           /* 0x38 bytes: per key and channel */
    struct {
        Float slope;                /* (v[k+1] - v[k]) / step */
        Float m;                    /* the spline's second derivative at the key */
    } c[PATH_CHANNELS];
} PathCoef;

typedef struct Path {               /* 0x14 bytes */
    Uint32 n;                       /* keys */
    Float length;                   /* the distance along all the keys */
    Float *t;                       /* the distance at each key */
    PathKey *keys;
    PathCoef *coef;
} Path;

Float *spline_steps(Uint32 n, Float *t);
void spline_slopes(Uint32 n, Float *h, Float *y, Uint32 ystep, Float *d, Uint32 dstep);
Sint32 spline_solve(Uint32 n, Float *t, Float *h, Float *y, Uint32 ystep, Float *m, Uint32 mstep);
void path_free(Path *p);
Path *path_open(PathKey *keys);
void path_eval(Path *p, Float t, NJS_POINT3 *pos, Angle *ang, Sint32 *extra);

#endif

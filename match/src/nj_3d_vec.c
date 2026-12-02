/* nj_3d_vec.c: Ninja's matrix-times-point and matrix-times-vector routines: njCalcPoint (a point through a matrix, or
   the current matrix when m is NULL, w = 1), njCalcVector (a direction through it, w = 0) and njGetTranslation (a
   matrix's translation column, or the current one's).

   The SH-4 instructions: fipr (a dot product: FVm is the vector, FVn the matrix row, as Ninja's own code has them) and
   ftrv (the XMTRX, the current matrix, times a vector). On the host (the port) the same arithmetic is sh4_fpu_host.h's
   ika_fipr and ika_ftrv; the current matrix is read with njGetMatrix (nj_matrix.c) into a local, since the host's XMTRX
   is that file's own. */
#include "sdk.h"
#include "nj_3d_vec.h"

#ifdef __MWERKS__
#include <Sh4_mwerks.h>

/* a dot product of two vectors of four floats: FIPR(vector, row) */
#define FIPR(A, B) fipr((Float *)(A), (Float *)(B))

/* out[0..3] = the current matrix (XMTRX) times v[0..3] */
#define FTRV_CUR(V, OUT) ftrv((Float *)(V), (Float *)(OUT))

#else
#include <sh4_fpu_host.h>

#define FIPR(A, B) ika_fipr((A), (B))

/* out[0..3] = the current matrix times v[0..3]: its values are read with njGetMatrix, as the XMTRX is nj_matrix.c's */
#define FTRV_CUR(V, OUT) { \
    Float xm_[16]; \
    njGetMatrix((NJS_MATRIX *)xm_); \
    ika_ftrv(xm_, (V), (OUT)); \
}

#endif

/* 8C03C588: the point ps (w = 1) through the matrix m into pd; the current matrix when m is NULL. The w of the result
   is dropped; the rows are the matrix's first three (row k is m[k], m[4+k], m[8+k], m[12+k]) */
void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    Float *mp = (Float *)m;
    Float v[4], r[4], row[4];
    Sint32 k;

    v[0] = ps->x;
    v[1] = ps->y;
    v[2] = ps->z;
    v[3] = 1.0f;
    if (mp == 0) {
        FTRV_CUR(v, r);
    } else {
        for (k = 0; k < 3; k++) {
            row[0] = mp[k];
            row[1] = mp[4 + k];
            row[2] = mp[8 + k];
            row[3] = mp[12 + k];
            r[k] = FIPR(v, row);
        }
    }
    pd->x = r[0];
    pd->y = r[1];
    pd->z = r[2];
}

/* 8C03C664: the direction vs (w = 0) through the matrix m into vd; the current matrix when m is NULL. The rows are
   the matrix's first three with a 0 in place of the translation */
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    Float *mp = (Float *)m;
    Float v[4], r[4], row[4];
    Sint32 k;

    v[0] = vs->x;
    v[1] = vs->y;
    v[2] = vs->z;
    v[3] = 0.0f;
    if (mp == 0) {
        FTRV_CUR(v, r);
    } else {
        for (k = 0; k < 3; k++) {
            row[0] = mp[k];
            row[1] = mp[4 + k];
            row[2] = mp[8 + k];
            row[3] = 0.0f;
            r[k] = FIPR(v, row);
        }
    }
    vd->x = r[0];
    vd->y = r[1];
    vd->z = r[2];
}

/* 8C0577A8: the translation of the matrix m (its column 3: entries 12, 13, 14) into p; the current matrix's when m is
   NULL (read out of the XMTRX with njGetMatrix) */
void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p)
{
    Float *mp = (Float *)m;
    Float cur[16];

    if (mp == 0) {
        njGetMatrix((NJS_MATRIX *)cur);
        mp = cur;
    }
    p->x = mp[12];
    p->y = mp[13];
    p->z = mp[14];
}

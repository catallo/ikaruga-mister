/* nj_cnk_clip.c: the chunk models' clip test: njCnkModelClip says whether a model's bounding sphere is off the screen */
#include "sdk.h"

#ifdef __MWERKS__
#include <Sh4_mwerks.h>
#else
#include <sh4_fpu_host.h>
extern int ika_draw_plain __attribute__((weak));        /* host/lib.c (nj_cnk.h says what it is) */
#endif

/* 8C0416CC: njCnkModelClip(model): 1 when the model's sphere (its centre and radius r) is outside the view, 0 when any
   of it may show. The centre goes through the current matrix (XMTRX); with zn = -z: out when zn is more than the far
   clip (f_clip) plus r, or zn + r is not more than the near clip (n_clip); then the sphere's screen box (the centre's
   x and y times xad and yad, widened by r times the same) is tested against the clip's x and y limits scaled by zn + r. */
Sint32 njCnkModelClip(NJS_CNK_MODEL *model)
{
    Float v[4];
    Float r, zn, zr, x, y, rx, ry, a, b;

    v[0] = model->center.x;
    v[1] = model->center.y;
    v[2] = model->center.z;
    v[3] = 1.0f;
#ifdef __MWERKS__
    ftrv(v, v);
#else
    {
        NJS_MATRIX m;
        njGetMatrix(&m);
        if (&ika_draw_plain != 0 && ika_draw_plain) {
            /* the port's (nj_cnk.h, ika_draw_plain): the answer only says whether the model is drawn, so the centre
               goes through the matrix in the host's own floats (the model's FTRV was 1.3 ms of a heavy frame of stage
               2 on the DE10, 500 models asked a frame) */
            const Float *q = (const Float *)m;
            Float x = v[0], y = v[1], z = v[2];
            v[0] = q[0] * x + q[4] * y + q[8] * z + q[12];
            v[1] = q[1] * x + q[5] * y + q[9] * z + q[13];
            v[2] = q[2] * x + q[6] * y + q[10] * z + q[14];
        } else {
            ika_ftrv((Float *)m, v, v);
        }
    }
#endif
    r = model->r;
    zn = -v[2];
    if (zn > _nj_clip_.f_clip + r)
        return 1;
    zr = zn + r;
    if (!(zr > _nj_clip_.n_clip))
        return 1;
    x = v[0] * _nj_screen_.xad;
    rx = r * _nj_screen_.xad;
    y = v[1] * _nj_screen_.yad;
    ry = r * _nj_screen_.yad;
    a = x - rx;
    b = x + rx;
    if (a > _nj_clip_.x1 * zr)
        return 1;
    if (_nj_clip_.x0 * zr > b)
        return 1;
    a = y + ry;
    b = y - ry;
    if (y + ry > _nj_clip_.y1 * zr)
        return 1;
    if (_nj_clip_.y0 * zr > b)
        return 1;
    return 0;
}

/* nj_3d_view.c: Ninja's view set-up: njSetPerspective (the screen's distance and aspect from the field of view: the
   half angle's tangent njTan, then _nj_screen_'s xad, yad, ooxad, ooyad), njTan (the tangent of an angle, as fsca's sine
   over its cosine) and njControl3D (the mode flags: nj_flags).

   The SH-4 instruction: fsca (the sine and cosine of the angle's low 16 bits). On the host (the port) the same
   arithmetic is sh4_fpu_host.h's ika_fsca. */
#include "sdk.h"
#include "nj_3d_view.h"
#include "nj_draw2d.h"

#ifdef __MWERKS__
#include <Sh4_mwerks.h>

/* *S = sin(ANG), *C = cos(ANG): fsca, from the angle's low 16 bits */
#define FSCA(ANG, S, C) fsca((ANG), (S), (C))

#else
#include <sh4_fpu_host.h>

#define FSCA(ANG, S, C) ika_fsca((unsigned)(ANG), (S), (C))

#endif

/* 8C05C1A8: the tangent of the angle (65536 to a turn, its low 16 bits): fsca, then sine over cosine */
Float njTan(Angle n)
{
    Float s, c;

    FSCA(n, &s, &c);
    return s / c;
}

/* 8C05ACC0: the perspective for the field of view ang: the screen's distance is its width over twice the tangent of
   half the angle; xad and yad are the aspect times the distance (yad negated), ooxad and ooyad their inverses */
void njSetPerspective(Angle ang)
{
    Angle half;
    Float t, dist;

    half = (ang + (ang < 0)) >> 1;
    t = njTan(half);
    dist = _nj_screen_.w / (t * 2.0f);
    _nj_screen_.dist = dist;
    _nj_screen_.xad = _nj_screen_.ax * dist;
    _nj_screen_.yad = -(_nj_screen_.ay * dist);
    _nj_screen_.ooxad = 1.0f / _nj_screen_.xad;
    _nj_screen_.ooyad = 1.0f / _nj_screen_.yad;
}

/* 8C055B60: the mode flags (Ninja's nj_flags) */
void njControl3D(Uint32 flag)
{
    nj_flags = flag;
}

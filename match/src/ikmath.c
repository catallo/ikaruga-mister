/* ikmath.c: angles, points and the screen */
#include "ikmath.h"

/* 8C079584: the two angles of a direction. Not matching: the game's compiler makes x * x + z * z with fmac and
   reads v->y before it calls njSqrt; ours has no fmac. */
void vec_to_angles(NJS_VECTOR *v, Angle *ax, Angle *ay)
{
    Float x = v->x, z = v->z;

    *ay = (Angle)(atan2f(-x, -z) * RAD_TO_ANG);
    *ax = (Angle)(atan2f(v->y, njSqrt(x * x + z * z)) * RAD_TO_ANG);
}

/* 8C0795F4 */
void points_to_angles(NJS_POINT3 *from, NJS_POINT3 *to, Angle *ax, Angle *ay)
{
    NJS_VECTOR d;

    d.x = to->x - from->x;
    d.y = to->y - from->y;
    d.z = to->z - from->z;
    vec_to_angles(&d, ax, ay);
}

/* 8C079640: a point's place on the screen, as the playfield's units (the screen is on its side) */
void point_to_field(NJS_POINT3 *ps, NJS_POINT2 *out)
{
    NJS_POINT2 s;

    calc_screen(ps, &s);
    out->x = (s.y - 240.0f) * 30.0f / 240.0f;
    out->y = (s.x - 320.0f) * 40.0f / 320.0f;
}

/* 8C079694: njCalcPointEx, then a quarter turn */
void calc_point_rot(NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    Float x;

    njCalcPointEx(ps, pd);
    x = pd->x;
    pd->x = -pd->y;
    pd->y = x;
}

/* 8C0796B8 */
void translation_rot(NJS_POINT3 *p)
{
    Float x;

    njGetTranslation(0, p);
    x = p->x;
    p->x = -p->y;
    p->y = x;
}

/* 8C0796E0: the point at a distance and an angle (about Z) */
void polar_point(Float len, Angle ang, NJS_POINT3 *pd)
{
    NJS_POINT3 v;

    njPushMatrixEx();
    njRotateZ(0, ang);
    v.x = 0.0f;
    v.y = len;
    v.z = 0.0f;
    njCalcPointEx(&v, pd);
    njPopMatrixEx();
}

/* 8C079738: 1 if a screen position is well off the screen */
Sint32 screen_out(NJS_POINT2 *p)
{
    if (p->x < -320.0f) return 1;
    if (p->x > 960.0f) return 1;
    if (p->y < -240.0f) return 1;
    if (p->y > 800.0f) return 1;
    return 0;
}

/* 8C07977C: a point's screen position; 1 if off the screen */
Sint32 calc_screen(NJS_POINT3 *ps, NJS_POINT2 *out)
{
    NJS_POINT3 v;

    njCalcPointEx(ps, &v);
    njCalcScreen(&v, &out->x, &out->y);
    return screen_out(out);
}

/* 8C0797B0 */
Sint32 translation_screen(NJS_POINT2 *out)
{
    NJS_POINT3 v;

    njGetTranslation(0, &v);
    njCalcScreen(&v, &out->x, &out->y);
    return screen_out(out);
}

/* nj_3d_light.c: the multi-light sets' setters, for the Easy set (nj_mat_a) and the Simple one (nj_mat_b), numbered
   from 1 (light 0 is also written: the game's own shifts give it a bit of 0):
     njCnkSet...MultiLightPoint: the light's position (three floats, at 12 bytes a light from the set's start), and its
       point bit set in the set's flag word (word 20: bit 1 + 3 * the light's index; a negative index gives no bit).
     njCnkSet...MultiLightRange: the squares of the light's two distances (the far one first), in the range table
       (32 bytes a light from byte 0x6C of the set).
   The game's routines (FUN_8c03da0c, FUN_8c03da3e for the Easy set; FUN_8c043dd4, FUN_8c043e06 for the Simple one)
   are the same with the other set's words. */
#include "sdk.h"
#include "nj_3d_light.h"

/* 8C03DA0C: the Easy set's light's position */
void njCnkSetEasyMultiLightPoint(Int light, Float x, Float y, Float z)
{
    Int k = light - 1;
    Float *p = (Float *)nj_mat_a;

    p[3 * k] = x;
    p[3 * k + 1] = y;
    p[3 * k + 2] = z;
    nj_mat_a[20] |= (k >= 0) ? (2UL << (3 * k)) : (2UL >> (-3 * k));
}

/* 8C03DA3E: the Easy set's light's range: the far distance's square, then the near one's */
void njCnkSetEasyMultiLightRange(Int light, Float nrange, Float frange)
{
    Float *t = (Float *)((Uint8 *)nj_mat_a + 0x6C + 32 * (light - 1));

    t[0] = frange * frange;
    t[1] = nrange * nrange;
}

/* 8C043DD4: the Simple set's light's position */
void njCnkSetSimpleMultiLightPoint(Int light, Float x, Float y, Float z)
{
    Int k = light - 1;
    Float *p = (Float *)nj_mat_b;

    p[3 * k] = x;
    p[3 * k + 1] = y;
    p[3 * k + 2] = z;
    nj_mat_b[20] |= (k >= 0) ? (2UL << (3 * k)) : (2UL >> (-3 * k));
}

/* 8C043E06: the Simple set's light's range: the far distance's square, then the near one's */
void njCnkSetSimpleMultiLightRange(Int light, Float nrange, Float frange)
{
    Float *t = (Float *)((Uint8 *)nj_mat_b + 0x6C + 32 * (light - 1));

    t[0] = frange * frange;
    t[1] = nrange * nrange;
}

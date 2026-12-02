/* nj_3d_atan.c: the C library's arctangent, as the game has it: atan2f (y, x), which calls in_atan2s, and sets c_errno
   when the result is an infinity or a NaN; in_atan2s (atan of y / x, moved to the right quadrant: plus or minus pi
   when x is negative); in_atans (the arctangent of a float: its sign, its zeros, infinities and NaN, the reduction of
   the argument by 1/8 through in_fmods, and the polynomial app_atans for the reduced part); app_atans (x times the
   polynomial in x * x, by Horner: five steps from atans_c).

   The game's arithmetic: the polynomial's steps are fmac (a product with its sum, not rounded in between), and so is
   the reduction's 1 + k * r in one case (FMAC). The host (the port) makes them as the harness does: the product and the
   sum in double, rounded to single once; the SH-4 build has no fmac, so a product rounded and then a sum. */
#include "sdk.h"
#include "nj_3d_libm.h"
#include "nj_3d_atan.h"

#ifdef __MWERKS__
#define FMAC(A, B, C) ((A) * (B) + (C))
#else
#define FMAC(A, B, C) ((Float)((double)(A) * (double)(B) + (double)(C)))
#endif

/* 8C0756E0: app_atans(x) = x times the polynomial in t = x * x: acc = atans_c[0], then five steps acc = t * acc + the
   next of atans_c[1..5] */
Float app_atans(Float x)
{
    Float t, acc;
    Sint32 k;

    t = x * x;
    acc = atans_c[0];
    for (k = 1; k <= 5; k++)
        acc = FMAC(t, acc, atans_c[k]);
    return x * acc;
}

/* 8C076410: the arctangent of x (in radians, from -pi / 2 to pi / 2). The argument is reduced to r (x itself below 1,
   else (x - 1) / (x + 1)); r's quotient by 1/8 picks the step (in_fmods), whose constants are added to the base (0 or
   pi / 4) and the argument is made from r again; the result is base + app_atans(argument), with x's sign. */
Float in_atans(Float x)
{
    union { Float f; Uint32 u; } v;
    Uint32 xb, ab;
    Sint32 f, q, e;
    Float xa, base, arg, r, num, k13, res;

    v.f = x;
    xb = v.u;
    f = (xb & 0x80000000) ? 8 : 0;                  /* 8: the sign */
    if (x == 0.0f) {
        f |= 4;                                     /* 4: zero */
    } else if ((xb & 0x7FFFFFFF) == 0x7F800000) {
        f |= 2;                                     /* 2: an infinity */
    } else if (x != x) {
        f |= 1;                                     /* 1: a NaN */
    }
    if (f & 1)
        return _IFNANS;
    xa = (xb & 0x80000000) ? -x : x;
    v.f = xa;
    ab = v.u;
    e = (Sint32)((ab & 0x7F800000) >> 23) - 127;
    if (e >= 32) {
        if (f & 8)
            return -_HLFPAIS;
        return _HLFPAIS;
    }
    if (f & 4)
        return x;
    if (1.0f > xa) {
        base = _IFZEROS;
        r = xa;
    } else if (1.0f == xa) {
        if (f & 8)
            return -_QUOPAIS;
        return _QUOPAIS;
    } else {
        base = _QUOPAIS;
        r = (-1.0f + xa) / (1.0f + xa);
    }
    (void)in_fmods(r, atans_k[5], &q);
    if (q == 0) {
        arg = r;
    } else if (q == 1 || q == 2) {
        num = _NQUOTS + r;
        base = base + atans_k[0];
        k13 = 1.0f + in_ldexps(r, -2);
        arg = num / k13;
    } else if (q == 3 || q == 4) {
        num = _NHALFS + r;
        base = base + atans_k[1];
        k13 = 1.0f + in_ldexps(r, -1);
        arg = num / k13;
    } else if (q == 5 || q == 6) {
        num = r + atans_k[4];
        base = base + atans_k[2];
        k13 = FMAC(atans_k[3], r, 1.0f);
        arg = num / k13;
    } else if (q == 7 || q == 8) {
        base = base + _QUOPAIS;
        k13 = 1.0f + r;
        arg = (-1.0f + r) / k13;
    } else {
        arg = r;                                    /* not reached: the quotient of r by 1/8 is 0 to 7 */
    }
    res = base + app_atans(arg);
    if (f & 8)
        res = -res;
    return res;
}

/* 8C0765F4: the arctangent of y / x in the quadrant of (x, y): plus pi when x is negative and y is not, minus pi when
   both are */
Float in_atan2s(Float y, Float x)
{
    union { Float f; Uint32 u; } v;
    Float r;

    r = in_atans(y / x);
    v.f = x;
    if ((v.u & 0x80000000) == 0)
        return r;
    v.f = y;
    if ((v.u & 0x80000000) == 0)
        return _PAIS + r;
    return _NPAIS + r;
}

/* 8C077FC0: atan2f(y, x): in_atan2s, and c_errno for a result that is an infinity (0x44C) or a NaN (0x44D) */
Float atan2f(Float y, Float x)
{
    union { Float f; Uint32 u; } v;
    Float r;

    r = in_atan2s(y, x);
    v.f = r;
    if ((v.u & 0x7F800000) == 0x7F800000) {
        if ((v.u & 0x007FFFFF) == 0)
            c_errno = 0x44C;
        else
            c_errno = 0x44D;
    }
    return r;
}

/* nj_3d_libm.c: the C library's float routines the game calls: frexpf (the mantissa of a float in [0.5, 1) and its
   exponent), in_ldexps (a float times a power of two) and in_fmods (the remainder of x by y, and the quotient in *q,
   for the arctangent's reduction). The bits are read and written as the SH-4 code does, through a union.

   The host (the port) builds the same routines: its math.h declares frexpf, and these match it. */
#include "sdk.h"
#include "nj_3d_libm.h"

/* the largest and the smallest of a float's int conversion, as ftrc gives them (saturated; NaN gives the smallest) */
#define FTRC_SAT(F) (((F) != (F)) ? (Sint32)0x80000000 : ((F) >= 2147483648.0f) ? (Sint32)0x7FFFFFFF \
    : ((F) <= -2147483648.0f) ? (Sint32)0x80000000 : (Sint32)(F))

/* 8C074DF4: x = m * 2^e with 0.5 <= |m| < 1 (m keeps x's sign and its mantissa); *e = e. For 0 the exponent is 0 and x
   is given back; for an infinity or a NaN, x is given back, and c_errno is 0x44C (an infinity) or 0x44D (a NaN). */
Float frexpf(Float x, int *e)
{
    union { Float f; Uint32 u; } v;
    Uint32 bits;

    if (x == 0.0f) {
        *e = 0;
        return x;
    }
    v.f = x;
    bits = v.u;
    if ((bits & 0x7F800000) == 0x7F800000) {
        if ((bits & 0x007FFFFF) == 0)
            c_errno = 0x44C;
        else
            c_errno = 0x44D;
        return x;
    }
    *e = (Sint32)((bits & 0x7F800000) >> 23) - 126;
    bits = (bits & 0x80000000) | (bits & 0x007FFFFF) | 0x3F000000;
    v.u = bits;
    return v.f;
}

/* 8C076740: x * 2^n: the exponent is moved by n; a result out of the normal range is 0 (n below 0) or an infinity (n of
   0 or more), with x's sign; an infinity stays one, a NaN is given back as the NaN constant, a zero (or a denormal) as
   a zero with x's sign */
Float in_ldexps(Float x, Sint32 n)
{
    union { Float f; Uint32 u; } v;
    Uint32 bits, sign, ex, mant;
    Sint32 e2;

    v.f = x;
    bits = v.u;
    sign = bits & 0x80000000;
    ex = bits & 0x7F800000;
    mant = bits & 0x007FFFFF;
    if (ex == 0x7F800000) {
        if (mant != 0)
            return _IFNANS;
        return sign ? _NIFINFS : _IFINFS;
    }
    if (ex == 0)
        return sign ? _NIFZEROS : _IFZEROS;
    e2 = (Sint32)(ex >> 23) + n;
    if (e2 > 0 && e2 < 255) {
        v.u = sign | ((Uint32)e2 << 23) | mant;
        return v.f;
    }
    if (n >= 0)
        return sign ? _NIFINFS : _IFINFS;
    return sign ? _NIFZEROS : _IFZEROS;
}

/* 8C07664C: the remainder of x by y (x - q * y, q = x / y truncated, as the code takes it: for a quotient of 2^23 or
   more, the quotient itself; a quotient above 2^31 is taken less 2^32), with x's sign; the quotient as an int in *q
   (0 for the NaN and infinity cases, which give the NaN constant, or x for an infinite y). */
Float in_fmods(Float x, Float y, Sint32 *q)
{
    union { Float f; Uint32 u; } vx, vy, vr;
    Uint32 bx, by, sx, quo_bits;
    Float ax, ay, quo, qt, qa, rem;

    vx.f = x;
    vy.f = y;
    bx = vx.u;
    by = vy.u;
    if ((bx & 0x7F800000) == 0x7F800000) {
        *q = 0;
        return _IFNANS;
    }
    if ((by & 0x7F800000) == 0x7F800000) {
        if ((by & 0x007FFFFF) != 0) {
            *q = 0;
            return _IFNANS;
        }
    }
    if (y == 0.0f) {
        *q = 0;
        return _IFNANS;
    }
    if ((by & 0x7F800000) == 0x7F800000) {
        *q = 0;
        return x;
    }
    sx = bx & 0x80000000;
    vx.u = bx & 0x7FFFFFFF;
    vy.u = by & 0x7FFFFFFF;
    ax = vx.f;
    ay = vy.f;
    quo = ax / ay;
    vr.f = quo;
    quo_bits = vr.u;
    qt = quo;
    if ((quo_bits & 0x7F800000) < 0x4B000000)
        qt = (Float)FTRC_SAT(quo);
    if (qt > 2147483648.0f)
        qa = qt + -4294967296.0f;
    else
        qa = qt;
    *q = FTRC_SAT(qa);
    rem = ax - qt * ay;
    vr.f = rem;
    vr.u = vr.u | sx;
    return vr.f;
}

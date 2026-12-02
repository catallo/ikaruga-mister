/* own_math.c: the maths the game asks of the library beside the matrix stack, the port's own (OWNLIB_PLAN.md), in
   place of match/src/nj_3d_vec.c, nj_3d_view.c, nj_3d_collide.c, nj_camera.c, nj_3d_atan.c and nj_3d_libm.c:
   a point or a direction through a matrix (njCalcPoint, njCalcVector), a matrix's place (njGetTranslation), the
   tangent and the perspective (njTan, njSetPerspective), the mode flags (njControl3D), two spheres touching
   (njCollisionCheckSS), the camera's look-at and roll (njCameraExLookAt, njRotateZCameraEx) and the arctangent
   (atan2f, with the C library's two helpers the arcade's has).

   All of it feeds the game's logic (an aim, a hit, a turret's place), so each answer is the arcade's to the bit. What
   that fixes is the order of the sums and which of them the SH-4 makes in one step: a product added without being
   rounded first (fused), the FTRV and FIPR of sh4_fpu_host.h. The arctangent's constants are the arcade's own, read
   from its image (atans_c, atans_k and the named ones), not kept here. port/tools/own_math_check.c compares every
   routine with the decompiled library's over random calls. */
#include "sdk.h"
#include <math.h>
#include <sh4_fpu_host.h>
#include "nj_3d_libm.h"
#include "nj_draw2d.h"

extern NJS_SCREEN _nj_screen_;

/* a * b + c, the product not rounded: as the arcade's fmac in the camera's sums */
#define FUSED(a, b, c) fmaf((a), (b), (c))
/* the same made in double and rounded once: how the test harness models the fmac of the sphere test and the
   arctangent, which the decompiled files were proven against */
#define FUSED_D(a, b, c) ((Float)((double)(a) * (double)(b) + (double)(c)))

static Uint32 bits_of(Float f)
{
    union { Float f; Uint32 u; } v;
    v.f = f;
    return v.u;
}

/* (x, y, z, w) through m, or the current matrix for NULL: the first three of the result. A matrix in memory is
   taken row by row (w = 0 leaves its last column out) */
static void through(const Float *m, const Float *p, Float w, Float *out)
{
    Float v[4], r[4], row[4], cur[16];
    Sint32 k;

    v[0] = p[0], v[1] = p[1], v[2] = p[2], v[3] = w;
    if (m == 0) {
        njGetMatrix((NJS_MATRIX *)cur);
        ika_ftrv(cur, v, r);
    } else {
        for (k = 0; k < 3; k++) {
            row[0] = m[k], row[1] = m[4 + k], row[2] = m[8 + k];
            row[3] = w != 0.0f ? m[12 + k] : 0.0f;
            r[k] = ika_fipr(v, row);
        }
    }
    out[0] = r[0], out[1] = r[1], out[2] = r[2];
}

void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    through((const Float *)m, &ps->x, 1.0f, &pd->x);
}

void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    through((const Float *)m, &vs->x, 0.0f, &vd->x);
}

void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p)
{
    Float cur[16];
    const Float *f = (const Float *)m;

    if (f == 0) {
        njGetMatrix((NJS_MATRIX *)cur);
        f = cur;
    }
    p->x = f[12], p->y = f[13], p->z = f[14];
}

Float njTan(Angle n)
{
    Float s, c;
    ika_fsca((unsigned)n, &s, &c);
    return s / c;
}

/* the screen's distance for a field of view: half its width over the tangent of half the angle */
void njSetPerspective(Angle ang)
{
    NJS_SCREEN *sc = &_nj_screen_;
    Float d = sc->w / (njTan(ang / 2) * 2.0f);

    sc->dist = d;
    sc->xad = sc->ax * d;
    sc->yad = -(sc->ay * d);
    sc->ooxad = 1.0f / sc->xad;
    sc->ooyad = 1.0f / sc->yad;
}

void njControl3D(Uint32 flag)
{
    nj_flags = flag;
}

/* two spheres: 1 unless their centres are farther apart than their radii together */
Sint32 njCollisionCheckSS(const NJS_SPHERE *a, const NJS_SPHERE *b)
{
    Float dx = b->c.x - a->c.x, dy = b->c.y - a->c.y, dz = b->c.z - a->c.z;
    Float reach = a->r + b->r;
    Float far2 = FUSED_D(dz, dz, FUSED_D(dx, dx, dy * dy));

    return !(far2 > reach * reach);
}

/* v made one long; its y's square is the product rounded, the other two fused on */
static void unit3(Float *v)
{
    Float q = ika_fsrra(FUSED(v[2], v[2], FUSED(v[0], v[0], v[1] * v[1])));
    v[0] *= q, v[1] *= q, v[2] *= q;
}

/* the view from eye towards centre: back (from the centre to the eye), up with back's part taken out, and right
   across the two, as the rows of a matrix whose last column carries the eye; it goes onto the current matrix */
void njCameraExLookAt(const NJS_POINT3 *eye, const NJS_POINT3 *centre, const NJS_VECTOR *up)
{
    Float back[3], top[3], right[3], m[16], along;
    Sint32 k;

    back[0] = eye->x - centre->x, back[1] = eye->y - centre->y, back[2] = eye->z - centre->z;
    unit3(back);
    along = FUSED(up->z, back[2], FUSED(up->x, back[0], back[1] * up->y));
    top[0] = up->x - back[0] * along, top[1] = up->y - back[1] * along, top[2] = up->z - back[2] * along;
    unit3(top);
    right[0] = back[2] * top[1] - back[1] * top[2];
    right[1] = back[0] * top[2] - back[2] * top[0];
    right[2] = back[1] * top[0] - back[0] * top[1];
    for (k = 0; k < 3; k++) {
        m[4 * k] = right[k], m[4 * k + 1] = top[k], m[4 * k + 2] = back[k], m[4 * k + 3] = 0.0f;
    }
    m[12] = -(eye->x * right[0]) - eye->y * right[1] - eye->z * right[2];
    m[13] = -(eye->x * top[0]) - eye->y * top[1] - eye->z * top[2];
    m[14] = -(eye->x * back[0]) - eye->y * back[1] - eye->z * back[2];
    m[15] = 1.0f;
    njPostMultiMatrix(0, (const NJS_MATRIX *)m);
}

/* the view rolled: in each column its x and y parts turned by ang. The arcade's first column fuses the sine's
   product, its other three the cosine's (the same sum either way but for the last bit) */
void njRotateZCameraEx(Angle ang)
{
    Float m[16], s, c, x, y;
    Sint32 k;

    ika_fsca((unsigned)ang, &s, &c);
    njGetMatrix((NJS_MATRIX *)m);
    njPopMatrixEx();
    for (k = 0; k < 16; k += 4) {
        x = m[k], y = m[k + 1];
        m[k] = k == 0 ? FUSED(s, y, c * x) : FUSED(c, x, s * y);
        m[k + 1] = c * y - s * x;
    }
    if (njPushMatrixEx())
        njSetMatrix(0, (NJS_MATRIX *)m);
}

/* x * 2^n for a float's exponent moved; out of the normal range it is a zero (n below 0) or an infinity */
Float in_ldexps(Float x, Sint32 n)
{
    union { Float f; Uint32 u; } v;
    Uint32 sign, mant;
    Sint32 e;

    v.f = x;
    sign = v.u & 0x80000000, mant = v.u & 0x007FFFFF, e = (Sint32)(v.u >> 23 & 0xFF);
    if (e == 0xFF)
        return mant ? _IFNANS : sign ? _NIFINFS : _IFINFS;
    if (e != 0 && e + n > 0 && e + n < 255) {
        v.u = sign | (Uint32)(e + n) << 23 | mant;
        return v.f;
    }
    if (e != 0 && n >= 0)
        return sign ? _NIFINFS : _IFINFS;
    return sign ? _NIFZEROS : _IFZEROS;
}

/* a float as the SH-4's ftrc makes it an int: held at the ends, the least for a NaN */
static Sint32 to_int(Float f)
{
    if (f != f || f <= -2147483648.0f)
        return (Sint32)0x80000000;
    return f >= 2147483648.0f ? 0x7FFFFFFF : (Sint32)f;
}

/* what is left of x over y, with x's sign, and how many times y went, in *q */
Float in_fmods(Float x, Float y, Sint32 *q)
{
    union { Float f; Uint32 u; } v;
    Uint32 bx = bits_of(x), by = bits_of(y);
    Float ax, ay, n;

    *q = 0;
    if ((bx & 0x7F800000) == 0x7F800000 || y != y || y == 0.0f)
        return _IFNANS;
    if ((by & 0x7FFFFFFF) == 0x7F800000)
        return x;
    ax = fabsf(x), ay = fabsf(y);
    n = ax / ay;
    if ((bits_of(n) & 0x7F800000) < 0x4B000000)     /* below 2^23: its whole part */
        n = (Float)to_int(n);
    *q = to_int(n > 2147483648.0f ? n + -4294967296.0f : n);
    v.f = ax - n * ay;
    v.u |= bx & 0x80000000;
    return v.f;
}

/* a times the arcade's polynomial in a * a */
Float app_atans(Float a)
{
    Float t = a * a, sum = atans_c[0];
    Sint32 k;

    for (k = 1; k <= 5; k++)
        sum = FUSED_D(t, sum, atans_c[k]);
    return a * sum;
}

/* the arctangent. Past 1 the angle is a quarter of pi and that of (x - 1) / (x + 1); what is left, r, is under 1,
   and its eighths pick a known angle to take out again (the arcade's table: atans_k) before the polynomial */
Float in_atans(Float x)
{
    Uint32 b = bits_of(x);
    Sint32 minus = (b & 0x80000000) != 0, q;
    Float a, r, base, rest, res;

    if (x != x)
        return _IFNANS;
    a = minus ? -x : x;
    if ((Sint32)(bits_of(a) >> 23 & 0xFF) - 127 >= 32)
        return minus ? -_HLFPAIS : _HLFPAIS;
    if (x == 0.0f)
        return x;
    if (a == 1.0f)
        return minus ? -_QUOPAIS : _QUOPAIS;
    if (a < 1.0f) {
        base = _IFZEROS;
        r = a;
    } else {
        base = _QUOPAIS;
        r = (-1.0f + a) / (1.0f + a);
    }
    (void)in_fmods(r, atans_k[5], &q);
    rest = r;
    switch (q) {
    case 1: case 2:
        base = base + atans_k[0];
        rest = (_NQUOTS + r) / (1.0f + in_ldexps(r, -2));
        break;
    case 3: case 4:
        base = base + atans_k[1];
        rest = (_NHALFS + r) / (1.0f + in_ldexps(r, -1));
        break;
    case 5: case 6:
        base = base + atans_k[2];
        rest = (r + atans_k[4]) / FUSED_D(atans_k[3], r, 1.0f);
        break;
    case 7: case 8:
        base = base + _QUOPAIS;
        rest = (-1.0f + r) / (1.0f + r);
        break;
    }
    res = base + app_atans(rest);
    return minus ? -res : res;
}

Float in_atan2s(Float y, Float x)
{
    Float r = in_atans(y / x);

    if (!(bits_of(x) & 0x80000000))
        return r;
    return (bits_of(y) & 0x80000000 ? _NPAIS : _PAIS) + r;
}

Float atan2f(Float y, Float x)
{
    Float r = in_atan2s(y, x);
    Uint32 b = bits_of(r);

    if ((b & 0x7F800000) == 0x7F800000)
        c_errno = b & 0x007FFFFF ? 0x44D : 0x44C;
    return r;
}

/* x as a mantissa of a half to one and a power of two */
Float frexpf(Float x, int *e)
{
    union { Float f; Uint32 u; } v;

    v.f = x;
    if (x == 0.0f) {
        *e = 0;
        return x;
    }
    if ((v.u & 0x7F800000) == 0x7F800000) {
        c_errno = v.u & 0x007FFFFF ? 0x44D : 0x44C;
        return x;
    }
    *e = (Sint32)(v.u >> 23 & 0xFF) - 126;
    v.u = (v.u & 0x807FFFFF) | 0x3F000000;
    return v.f;
}

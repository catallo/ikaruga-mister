/* nj_3d_collide.c: Ninja's sphere test, njCollisionCheckSS: two spheres (x, y, z, radius) touch or overlap when the
   squared distance between their centres is not more than the square of their radii's sum. Returns 0 when they are
   apart, else 1 (touching counts as hitting).

   The game's arithmetic: the differences dx, dy, dz and the radii's sum s are single floats; the squared distance is
   dy*dy, then fmac (dx*dx + that) and fmac (dz*dz + that), with each product not rounded; s*s is rounded. Our SH-4 build
   has no fmac, so FMAC there is a product rounded then a sum. The host (the port) makes the fused product exactly as
   the harness's model does: the product and the sum in double, rounded to single once. */
#include "sdk.h"
#include "nj_3d_collide.h"

#ifdef __MWERKS__
#define FMAC(A, B, C) ((A) * (B) + (C))
#else
#define FMAC(A, B, C) ((Float)((double)(A) * (double)(B) + (double)(C)))
#endif

/* 8C055338: the spheres a and b: 0 when they are apart, 1 when they touch or overlap */
Sint32 njCollisionCheckSS(const NJS_SPHERE *a, const NJS_SPHERE *b)
{
    Float dx, dy, dz, s, d2;

    dx = b->c.x - a->c.x;
    dy = b->c.y - a->c.y;
    dz = b->c.z - a->c.z;
    s = a->r + b->r;
    d2 = dy * dy;
    d2 = FMAC(dx, dx, d2);
    d2 = FMAC(dz, dz, d2);
    if (d2 > s * s)
        return 0;
    return 1;
}

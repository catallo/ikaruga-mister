/* nj_camera.c: Ninja's camera routines (CameraEx): njCameraExLookAt, which makes the view matrix that looks from the eye to the
   centre with up as the up direction, and njRotateZCameraEx, which rolls the view about its axis. Both work on the current
   matrix (the XMTRX and the matrix stack, nj_matrix.c). */
#include "sdk.h"

#ifdef __MWERKS__
#include <Sh4_mwerks.h>

/* *S = sin(ANG), *C = cos(ANG): fsca, from the angle's low 16 bits */
#define FSCA(ANG, S, C) fsca((ANG), (S), (C))

/* X = 1 / sqrt(X) in place (the instruction's form: the compiler's fsrra changes its operand) */
#define CAM_FSRRA(X) fsrra(X)

/* A * B + C as the game's fmac does it: its product is not rounded before the add. Our compiler's fmul and fadd round it,
   which the test's second run allows for (match/GUIDE.md) */
#define CAM_FMAC(A, B, C) ((A) * (B) + (C))

#else
#include <math.h>
#include <sh4_fpu_host.h>

#define FSCA(ANG, S, C) ika_fsca((unsigned)(ANG), (S), (C))
#define CAM_FSRRA(X) ((X) = ika_fsrra(X))
#define CAM_FMAC(A, B, C) fmaf((A), (B), (C))

#endif

/* 8C03CB76: njCameraExLookAt(eye, centre, up): the view looks from eye to centre. Its forward axis f is the unit vector from
   the centre to the eye, its up axis u is up with f taken out, normalised, and its right axis r is u times f. The view matrix
   has these three as its rows, and minus the eye's dot product with each as its translation; it is post-multiplied into the
   current matrix. The matrix is column-major: column 0 is (r.x, u.x, f.x, 0), column 3 the translation and a 1. Each sum of
   three products is a chain of the game's fmac, in the listing's order: the product computed first is rounded, and the two
   others are fused into the sum as they come. */
void njCameraExLookAt(const NJS_POINT3 *eye, const NJS_POINT3 *centre, const NJS_VECTOR *up)
{
    Float f[3], u[3], r[3], m[16];
    Float q, dot;

    f[0] = eye->x - centre->x;
    f[1] = eye->y - centre->y;
    f[2] = eye->z - centre->z;
    q = CAM_FMAC(f[2], f[2], CAM_FMAC(f[0], f[0], f[1] * f[1]));
    CAM_FSRRA(q);
    f[0] = f[0] * q;
    f[1] = f[1] * q;
    f[2] = f[2] * q;

    dot = CAM_FMAC(up->z, f[2], CAM_FMAC(up->x, f[0], f[1] * up->y));
    u[0] = up->x - f[0] * dot;
    u[1] = up->y - f[1] * dot;
    u[2] = up->z - f[2] * dot;
    q = CAM_FMAC(u[2], u[2], CAM_FMAC(u[0], u[0], u[1] * u[1]));
    CAM_FSRRA(q);
    u[0] = u[0] * q;
    u[1] = u[1] * q;
    u[2] = u[2] * q;

    r[0] = f[2] * u[1] - f[1] * u[2];
    r[1] = f[0] * u[2] - f[2] * u[0];
    r[2] = f[1] * u[0] - f[0] * u[1];

    m[0] = r[0];
    m[1] = u[0];
    m[2] = f[0];
    m[3] = 0.0f;
    m[4] = r[1];
    m[5] = u[1];
    m[6] = f[1];
    m[7] = 0.0f;
    m[8] = r[2];
    m[9] = u[2];
    m[10] = f[2];
    m[11] = 0.0f;
    m[12] = -(eye->x * r[0]) - eye->y * r[1] - eye->z * r[2];
    m[13] = -(eye->x * u[0]) - eye->y * u[1] - eye->z * u[2];
    m[14] = -(eye->x * f[0]) - eye->y * f[1] - eye->z * f[2];
    m[15] = 1.0f;
    njPostMultiMatrix(0, (const NJS_MATRIX *)m);
}

/* 8C03C908: njRotateZCameraEx(ang): the view rolled by ang: the current matrix is taken and the stack popped, and its copy's
   columns 0 and 1 are turned in each row (entry 0 of a row becomes c * entry 0 + s * entry 1, entry 1 becomes c * entry 1 -
   s * entry 0, with the sine s and cosine c of ang); the other entries are the matrix's own, as they were, and the result is
   pushed as the current matrix (only when the stack has room). */
void njRotateZCameraEx(Angle ang)
{
    Float b[16], n[16];
    Float s, c;

    FSCA(ang, &s, &c);
    njGetMatrix((NJS_MATRIX *)n);
    njPopMatrixEx();
    syMemCopy4(b, n, 16);
    n[0] = CAM_FMAC(s, b[1], c * b[0]);
    n[1] = c * b[1] - s * b[0];
    n[4] = CAM_FMAC(c, b[4], s * b[5]);
    n[5] = c * b[5] - s * b[4];
    n[8] = CAM_FMAC(c, b[8], s * b[9]);
    n[9] = c * b[9] - s * b[8];
    n[12] = CAM_FMAC(c, b[12], s * b[13]);
    n[13] = c * b[13] - s * b[12];
    if (njPushMatrixEx())
        njSetMatrix(0, (NJS_MATRIX *)n);
}

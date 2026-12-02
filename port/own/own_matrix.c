/* own_matrix.c: the matrix stack and its maths, the port's own (OWNLIB_PLAN.md): what the game's calls njInitMatrix,
   njUnitMatrix, njGetMatrix, njSetMatrix, njPushMatrixEx, njPopMatrixEx, njTranslate(Ex), njScale(Ex), njRotateX/Y/Z,
   njRotateEx, njUnitRotPortion, njCalcPointEx, njPostMultiMatrix and njQuaternionEx(2) have to do, in place of
   match/src/nj_matrix.c.

   A matrix is 16 floats, column by column: m[4c + r]. The current matrix is the port's own array; the stack is the
   buffer the game hands njInitMatrix, 64 bytes a slot.

   The game's logic reads these answers (a turret's place, a bullet's start), so they are the arcade's to the bit:
   the arcade makes a matrix times a vector with the SH-4's FTRV, a row times a vector with FIPR and a sine and cosine
   with FSCA, none of which rounds as four multiplies and three adds do. port/include/sh4_fpu_host.h has the three as
   the chip makes them, and every product here is made with the one the arcade's result comes from: the current
   matrix by FTRV, a matrix in memory row by row by FIPR (the vector first). port/tools/own_matrix_check.c compares
   every routine with the decompiled library's, bit for bit, over random calls.

   While the tasks' draw routines run (ika_in_draw; ika_draw_matrix, the MiSTer's default) the products of the current
   matrix are plain floats: what is made then is only drawn (see nj_matrix.c's note; the FTRV's model costs 2
   microseconds on the DE10 and a stage asks a thousand a frame). */
#include "sdk.h"
#include <sh4_fpu_host.h>
#include "own.h"

int ika_draw_matrix __attribute__((weak));
int ika_in_draw __attribute__((weak));

static Float cur[16];
static Float *stack_base, *stack_top, *stack_last;
static const Float unit[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };

const Float *own_matrix_cur(void) { return cur; }

static void copy16(Float *to, const Float *from)
{
    Sint32 i;
    for (i = 0; i < 16; i++)
        to[i] = from[i];
}

/* the current matrix times v */
static void cur_times(const Float *v, Float *out)
{
    if (&ika_draw_matrix != 0 && ika_draw_matrix && ika_in_draw) {
        Float x = v[0], y = v[1], z = v[2], w = v[3];
        Float o0 = cur[0] * x + cur[4] * y + cur[8] * z + cur[12] * w;
        Float o1 = cur[1] * x + cur[5] * y + cur[9] * z + cur[13] * w;
        Float o2 = cur[2] * x + cur[6] * y + cur[10] * z + cur[14] * w;
        Float o3 = cur[3] * x + cur[7] * y + cur[11] * z + cur[15] * w;
        out[0] = o0, out[1] = o1, out[2] = o2, out[3] = o3;
        return;
    }
    ika_ftrv(cur, v, out);
}

/* a matrix in memory times v: each row with the vector, the vector first */
static void mem_times(const Float *m, const Float *v, Float *out)
{
    Float row[4];
    Sint32 r;
    for (r = 0; r < 4; r++) {
        row[0] = m[r], row[1] = m[4 + r], row[2] = m[8 + r], row[3] = m[12 + r];
        if (&ika_draw_matrix != 0 && ika_draw_matrix && ika_in_draw)
            out[r] = v[0] * row[0] + v[1] * row[1] + v[2] * row[2] + v[3] * row[3];
        else
            out[r] = ika_fipr(v, row);
    }
}

/* a turn by ang about an axis (0 x, 1 y, 2 z) changes two columns, c0 and c1: they become the matrix times a and
   times b, the turn's own two columns */
static void turn(Float *m, Sint32 axis, Angle ang)
{
    static const Sint32 cols[3][2] = { { 1, 2 }, { 0, 2 }, { 0, 1 } };
    Float s, c, a[4], b[4], ra[4], rb[4];
    Sint32 c0 = cols[axis][0], c1 = cols[axis][1], k;

    ika_fsca((unsigned)ang, &s, &c);
    a[0] = a[1] = a[2] = a[3] = 0.0f;
    b[0] = b[1] = b[2] = b[3] = 0.0f;
    if (axis == 0) {
        a[1] = c, a[2] = s, b[1] = -s, b[2] = c;
    } else if (axis == 1) {
        a[0] = c, a[2] = -s, b[0] = s, b[2] = c;
    } else {
        a[0] = c, a[1] = s, b[0] = -s, b[1] = c;
    }
    if (m != 0) {
        mem_times(m, a, ra);
        mem_times(m, b, rb);
    } else {
        cur_times(a, ra);
        cur_times(b, rb);
        m = cur;
    }
    for (k = 0; k < 4; k++)
        m[4 * c0 + k] = ra[k], m[4 * c1 + k] = rb[k];
}

/* the stack in the game's buffer: nSize slots of 64 bytes from pBuf, on 32-byte bounds; the first holds the unit
   matrix, which the current one starts as */
void njInitMatrix(NJS_MATRIX *pBuf, Uint32 nSize)
{
    Uint32 p = (Uint32)pBuf, base = (p + 0x1F) & 0xFFFFFFE0;

    stack_base = stack_top = (Float *)base;
    stack_last = (Float *)(base + (((nSize * 0x40 + p) - base) & 0xFFFFFFE0) - 0x40);
    copy16(stack_base, unit);
    copy16(cur, unit);
}

void njUnitMatrix(NJS_MATRIX *m)
{
    copy16(m != 0 ? (Float *)m : cur, unit);
}

void njGetMatrix(NJS_MATRIX *m)
{
    copy16((Float *)m, cur);
}

void njSetMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    copy16(md != 0 ? (Float *)md : cur, (const Float *)ms);
}

/* the current matrix kept in the next slot; 0 when there is none left */
Bool njPushMatrixEx(void)
{
    if (stack_top == stack_last)
        return 0;
    stack_top += 16;
    copy16(stack_top, cur);
    return 1;
}

/* the last one kept is the current matrix again; 0 when none is kept */
Bool njPopMatrixEx(void)
{
    if (stack_top == stack_base)
        return 0;
    copy16(cur, stack_top);
    stack_top -= 16;
    return 1;
}

/* the first three columns times sx, sy and sz */
void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    Float *p = m != 0 ? (Float *)m : cur;
    Sint32 k;

    for (k = 0; k < 4; k++)
        p[k] = p[k] * sx;
    for (k = 0; k < 4; k++)
        p[4 + k] = p[4 + k] * sy;
    for (k = 0; k < 4; k++)
        p[8 + k] = p[8 + k] * sz;
}

void njScaleEx(NJS_VECTOR *v)
{
    njScale(0, v->x, v->y, v->z);
}

/* the fourth column becomes the matrix times (x, y, z, 1) */
void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    Float v[4], r[4];
    Float *p = (Float *)m;
    Sint32 k;

    v[0] = x, v[1] = y, v[2] = z, v[3] = 1.0f;
    if (p != 0) {
        mem_times(p, v, r);
    } else {
        cur_times(v, r);
        p = cur;
    }
    for (k = 0; k < 4; k++)
        p[12 + k] = r[k];
}

void njTranslateEx(NJS_VECTOR *v)
{
    njTranslate(0, v->x, v->y, v->z);
}

void njRotateX(NJS_MATRIX *m, Angle ang) { turn((Float *)m, 0, ang); }
void njRotateY(NJS_MATRIX *m, Angle ang) { turn((Float *)m, 1, ang); }
void njRotateZ(NJS_MATRIX *m, Angle ang) { turn((Float *)m, 2, ang); }

/* the current matrix turned by ang's three angles (x, y, z), each only when it is not 0: y, x, z when lv is above 0,
   else z, y, x */
void njRotateEx(Angle *ang, Sint32 lv)
{
    Angle x = ang[0], y = ang[1], z = ang[2];

    if (lv > 0) {
        if (y) turn(0, 1, y);
        if (x) turn(0, 0, x);
        if (z) turn(0, 2, z);
    } else {
        if (z) turn(0, 2, z);
        if (y) turn(0, 1, y);
        if (x) turn(0, 0, x);
    }
}

/* the 3 by 3 corner made the unit matrix's, the rest kept */
void njUnitRotPortion(NJS_MATRIX *m)
{
    Float *p = m != 0 ? (Float *)m : cur;

    p[0] = 1.0f, p[1] = 0.0f, p[2] = 0.0f;
    p[4] = 0.0f, p[5] = 1.0f, p[6] = 0.0f;
    p[8] = 0.0f, p[9] = 0.0f, p[10] = 1.0f;
}

/* a point through the current matrix */
void njCalcPointEx(NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    Float v[4], r[4];

    v[0] = ps->x, v[1] = ps->y, v[2] = ps->z, v[3] = 1.0f;
    cur_times(v, r);
    pd->x = r[0], pd->y = r[1], pd->z = r[2];
}

/* ms times a matrix, column by column: the current one (md NULL), or md with the current one kept. The products are
   ms's, as the chip's FTRV makes them with ms loaded */
void njPostMultiMatrix(NJS_MATRIX *md, const NJS_MATRIX *ms)
{
    Float *d = md != 0 ? (Float *)md : cur;
    Float res[16];
    Sint32 j;

    for (j = 0; j < 4; j++)
        ika_ftrv((const Float *)ms, d + 4 * j, res + 4 * j);
    copy16(d, res);
}

/* the current matrix times the rotation of the quaternion (w, x, y, z): its first three columns become the matrix
   times the rotation's, the fourth is kept. The rotation's entries are summed in the arcade's order (a product and
   an add are two roundings there) */
static void quat(Float w, Float x, Float y, Float z)
{
    Float ww = w * w, xx = x * x, yy = y * y, zz = z * z, xy = x * y, xz = x * z, yz = y * z;
    Float s1, q1, q2, q3, q4, q5, w2m1, a[4], b[4], c[4], ra[4], rb[4], rc[4];
    Sint32 k;

    s1 = w * z + xy;
    q1 = w * y + -xz;
    q2 = w * z + -xy;
    w2m1 = (ww + ww) - 1.0f;
    a[0] = (xx + xx) + w2m1, a[1] = s1 + s1, a[2] = -q1 + -q1, a[3] = 0.0f;
    q3 = w * x + yz;
    b[0] = -q2 + -q2, b[1] = (yy + yy) + w2m1, b[2] = q3 + q3, b[3] = 0.0f;
    q4 = w * y + xz;
    q5 = w * x + -yz;
    c[0] = q4 + q4, c[1] = -q5 + -q5, c[2] = (zz + zz) + w2m1, c[3] = 0.0f;
    ika_ftrv(cur, a, ra);
    ika_ftrv(cur, b, rb);
    ika_ftrv(cur, c, rc);
    for (k = 0; k < 4; k++)
        cur[k] = ra[k], cur[4 + k] = rb[k], cur[8 + k] = rc[k];
}

void njQuaternionEx(NJS_QUATERNION *qua)
{
    const Float *q = (const Float *)qua;
    quat(q[0], q[1], q[2], q[3]);
}

void njQuaternionEx2(Float re, Float im[3])
{
    quat(re, im[0], im[1], im[2]);
}

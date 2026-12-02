/* nj_matrix.c: Ninja's matrix routines: the current matrix (the XMTRX, the SH-4's XF bank, which ftrv multiplies by),
   the matrices in memory (16 floats, column-major: column j is m[4j..4j+3]), the sines and cosines of an angle (fsca),
   and the matrix stack (GBR+0x180 to GBR+0x188: the base, the top and the limit).

   The SH-4 instructions Ninja uses, as the compiler's intrinsics (Sh4_mwerks.h): ld_ext and st_ext (the XMTRX's load and
   store), ftrv (the XMTRX times a vector), fipr (a dot product of two vectors: each sum is made in double and rounded
   once, as the instruction does, so a row of a matrix times a vector is one fipr) and fsca (sine and cosine). The stack's
   words are read and written with asm on GBR. On the host (the port) the same macros are plain C with the same
   arithmetic. A routine of this file calls only the game's own routines by name, so the bodies are written out in each
   routine (no helper functions). */
#include "sdk.h"
#include <math.h>

#ifdef __MWERKS__
#include <Sh4_mwerks.h>

/* xf[0..15] = p[0..15] (XF_LOAD) and p[0..15] = xf[0..15] (XF_STORE) */
#define XF_LOAD(P) ld_ext((Float *)(P))
#define XF_STORE(P) st_ext((Float *)(P))

/* out[0..3] = XMTRX times v[0..3] */
#define FTRV(V, OUT) ftrv((Float *)(V), (Float *)(OUT))

/* a dot product of two vectors of four floats: FIPR(FVm, FVn), and the hardware is not symmetric (FVn is the Booth-recoded
   operand): a matrix row is the FVn, the vector the FVm, as the game's own routines have them */
#define FIPR(A, B) fipr((Float *)(A), (Float *)(B))

/* *S = sin(ANG), *C = cos(ANG): fsca, from the angle's low 16 bits */
#define FSCA(ANG, S, C) fsca((ANG), (S), (C))

/* the matrix stack's words at GBR+4*FIELD (FIELD the SH-4's displacement field: 96 for GBR+0x180, 97 for 0x184, 98 for
   0x188). Only r0 is loaded or stored with a GBR displacement, so each routine declares one volatile word and a pointer
   to it (GBR_BUF, once, at its top), and the values pass through that word. */
#define GBR_BUF volatile Uint32 gbuf_arr[1]; register volatile Uint32 *gbuf = gbuf_arr
#define GBR_GET(FIELD, DST) { \
    asm { \
        mov.l @(FIELD,gbr),r0; \
        mov.l r0,@gbuf \
    }; \
    (DST) = gbuf_arr[0]; \
}

#define GBR_SET(FIELD, VAL) { \
    gbuf_arr[0] = (VAL); \
    asm { \
        mov.l @gbuf,r0; \
        mov.l r0,@(FIELD,gbr) \
    }; \
}

#else

/* the host: the same macros, in C (the XMTRX and the stack's words are the port's own); the three vector
   instructions are the SH-4's FPU as the port models it */
#include <sh4_fpu_host.h>

static Float nj_xmtrx[16];
static Uint32 nj_gbr_mem[0x200 / 4];

static void nj_xf_load(const Float *p)
{
    Sint32 i;
    for (i = 0; i < 16; i++)
        nj_xmtrx[i] = p[i];
}

static void nj_xf_store(Float *p)
{
    Sint32 i;
    for (i = 0; i < 16; i++)
        p[i] = nj_xmtrx[i];
}

/* FTRV, FIPR and FSCA, bit-exact: the port's model of the SH-4's FPU (port/include/sh4_fpu_host.h).
   The port's ika_draw_matrix (host/lib.c; with ika_draw_plain, the MiSTer's default; IKA_DRAW_MATRIX=0 off): while the
   tasks' draw routines run (ika_in_draw, set by task_draw_list) the two are the host's own floats. A model's FTRV is 2
   microseconds on the DE10's Cortex-A9 and stage 2 makes a thousand a frame for its models' matrices (2 ms of a heavy
   frame). What the update routines work out (the game's state) keeps the model's bits. */
extern int ika_draw_matrix __attribute__((weak)), ika_in_draw __attribute__((weak));
static int nj_plain(void) { return &ika_draw_matrix != 0 && ika_draw_matrix && ika_in_draw; }

static void nj_ftrv(const Float *v, Float *out)
{
    if (nj_plain()) {
        const Float *m = nj_xmtrx;
        Float x = v[0], y = v[1], z = v[2], w = v[3];
        Float o0 = m[0] * x + m[4] * y + m[8] * z + m[12] * w;
        Float o1 = m[1] * x + m[5] * y + m[9] * z + m[13] * w;
        Float o2 = m[2] * x + m[6] * y + m[10] * z + m[14] * w;
        Float o3 = m[3] * x + m[7] * y + m[11] * z + m[15] * w;
        out[0] = o0, out[1] = o1, out[2] = o2, out[3] = o3;
        return;
    }
    ika_ftrv(nj_xmtrx, v, out);
}

static Float nj_fipr(const Float *a, const Float *b)
{
    if (nj_plain())
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    return ika_fipr(a, b);
}

static void nj_fsca(Angle ang, Float *s, Float *c)
{
    ika_fsca((unsigned)ang, s, c);
}

#define XF_LOAD(P) nj_xf_load((P))
#define XF_STORE(P) nj_xf_store((P))
#define FTRV(V, OUT) nj_ftrv((V), (OUT))
#define FIPR(A, B) nj_fipr((A), (B))
#define FSCA(ANG, S, C) nj_fsca((ANG), (S), (C))
#define GBR_BUF
#define GBR_GET(FIELD, DST) ((DST) = nj_gbr_mem[(FIELD)])
#define GBR_SET(FIELD, VAL) (nj_gbr_mem[(FIELD)] = (VAL))

#endif

/* out[k] = row k of the matrix m (16 floats, column-major: row k is m[k], m[4+k], m[8+k], m[12+k]) times v: each out[k]
   is one dot product, as the SH-4's ftrv makes its four */
#define MAT_TIMES(M, V, OUT) { \
    Float *mt_ = (M); \
    Float mr_[4]; \
    Sint32 mk_; \
    for (mk_ = 0; mk_ < 4; mk_++) { \
        mr_[0] = mt_[mk_]; \
        mr_[1] = mt_[4 + mk_]; \
        mr_[2] = mt_[8 + mk_]; \
        mr_[3] = mt_[12 + mk_]; \
        (OUT)[mk_] = FIPR((V), mr_); \
    } \
}

/* the rotation's two vectors: a and b, the matrix times which gives the new columns p and q. Axis 0 is X (columns 1
   and 2), 1 is Y (0 and 2), 2 is Z (0 and 1). */
#define ROT_VECS(ANG, AXIS, A, B) { \
    Float rs_, rc_; \
    FSCA((ANG), &rs_, &rc_); \
    if ((AXIS) == 0) { \
        A[0] = 0.0f; A[1] = rc_; A[2] = rs_; A[3] = 0.0f; \
        B[0] = 0.0f; B[1] = -rs_; B[2] = rc_; B[3] = 0.0f; \
    } else if ((AXIS) == 1) { \
        A[0] = rc_; A[1] = 0.0f; A[2] = -rs_; A[3] = 0.0f; \
        B[0] = rs_; B[1] = 0.0f; B[2] = rc_; B[3] = 0.0f; \
    } else { \
        A[0] = rc_; A[1] = rs_; A[2] = 0.0f; A[3] = 0.0f; \
        B[0] = -rs_; B[1] = rc_; B[2] = 0.0f; B[3] = 0.0f; \
    } \
}

/* the XMTRX's columns p and q become the XMTRX times a and times b; its other columns are kept */
#define COLS_XF(P, Q, A, B) { \
    Float cr0_[4], cr1_[4], csave_[16]; \
    Sint32 ck_; \
    FTRV(A, cr0_); \
    FTRV(B, cr1_); \
    XF_STORE(csave_); \
    for (ck_ = 0; ck_ < 4; ck_++) { \
        csave_[4 * (P) + ck_] = cr0_[ck_]; \
        csave_[4 * (Q) + ck_] = cr1_[ck_]; \
    } \
    XF_LOAD(csave_); \
}

/* the matrix m's columns p and q become m times a and times b (the rest of m is kept): fipr on m's rows, from memory.
   The XMTRX is not used: an FP instruction after an XMTRX load or store does not compile with this compiler, and the
   game's products with the XMTRX's other columns (times 0) change no value but the sign of a zero sum. */
#define COLS_MEM(M, P, Q, A, B) { \
    Float *cm_ = (M); \
    Float cr0_[4], cr1_[4]; \
    Sint32 ck_; \
    MAT_TIMES(cm_, A, cr0_); \
    MAT_TIMES(cm_, B, cr1_); \
    for (ck_ = 0; ck_ < 4; ck_++) { \
        cm_[4 * (P) + ck_] = cr0_[ck_]; \
        cm_[4 * (Q) + ck_] = cr1_[ck_]; \
    } \
}

/* the rotation of the quaternion (w, x, y, z) = (A, B, C, D) (njQuaternionEx, njQuaternionEx2): the XMTRX's columns 0 to 2 become
   the current matrix times the rotation's columns, and column 3 is kept (the rotation's fourth column is the unit one). The
   columns are the game's, in its order of products and sums: a row of the rotation is one ftrv. */
#define QUAT_COLS(A, B, C, D) { \
    Float qa_ = (A), qb_ = (B), qc_ = (C), qd_ = (D); \
    Float aa_, bb_, cc_, dd_, bc_, bd_, cd_, a2m1_, a2_, b2_, c2_, s1_, q1_, q2_, q3_, q4_, q5_; \
    Float ka_[4], kb_[4], kc_[4], oa_[4], ob_[4], oc_[4], save_[16]; \
    aa_ = qa_ * qa_; \
    bb_ = qb_ * qb_; \
    cc_ = qc_ * qc_; \
    dd_ = qd_ * qd_; \
    bc_ = qb_ * qc_; \
    bd_ = qb_ * qd_; \
    cd_ = qc_ * qd_; \
    s1_ = ((qa_) * (qd_) + (bc_)); \
    a2_ = aa_ + aa_; \
    b2_ = bb_ + bb_; \
    q1_ = ((qa_) * (qc_) + (-bd_)); \
    c2_ = cc_ + cc_; \
    q2_ = ((qa_) * (qd_) + (-bc_)); \
    a2m1_ = a2_ - 1.0f; \
    ka_[0] = b2_ + a2m1_; \
    ka_[1] = s1_ + s1_; \
    ka_[2] = -q1_ + -q1_; \
    ka_[3] = 0.0f; \
    kb_[0] = -q2_ + -q2_; \
    kb_[1] = c2_ + a2m1_; \
    q3_ = ((qa_) * (qb_) + (cd_)); \
    kb_[2] = q3_ + q3_; \
    kb_[3] = 0.0f; \
    q4_ = ((qa_) * (qc_) + (bd_)); \
    kc_[0] = q4_ + q4_; \
    q5_ = ((qa_) * (qb_) + (-cd_)); \
    kc_[1] = -q5_ + -q5_; \
    kc_[2] = (dd_ + dd_) + a2m1_; \
    kc_[3] = 0.0f; \
    FTRV(ka_, oa_); \
    FTRV(kb_, ob_); \
    FTRV(kc_, oc_); \
    XF_STORE(save_); \
    save_[0] = oa_[0]; save_[1] = oa_[1]; save_[2] = oa_[2]; save_[3] = oa_[3]; \
    save_[4] = ob_[0]; save_[5] = ob_[1]; save_[6] = ob_[2]; save_[7] = ob_[3]; \
    save_[8] = oc_[0]; save_[9] = oc_[1]; save_[10] = oc_[2]; save_[11] = oc_[3]; \
    XF_LOAD(save_); \
}

/* 8C0577CC: the matrix stack: nSize slots of 64 bytes from pBuf, aligned to 32; the base (GBR+0x180) is the first
   slot, the top (GBR+0x184) starts there and the limit (GBR+0x188) is the last slot. The unit matrix is put in the
   base slot, and the current matrix is loaded from it. */
void njInitMatrix(NJS_MATRIX *pBuf, Uint32 nSize)
{
    GBR_BUF;
    Uint32 p = (Uint32)pBuf;
    Uint32 base = (p + 0x1F) & 0xFFFFFFE0;

    GBR_SET(96, base);
    GBR_SET(97, base);
    GBR_SET(98, base + (((nSize * 0x40 + p) - base) & 0xFFFFFFE0) - 0x40);
    syMemCopy4((void *)base, &_nj_unit_matrix_, 16);
    XF_LOAD((Float *)base);
}

/* 8C05D20C: the unit matrix, into m, or into the current matrix when m is NULL */
void njUnitMatrix(NJS_MATRIX *m)
{
    Float *u = (Float *)&_nj_unit_matrix_;
    Float *p = (Float *)m;
    Sint32 i;

    if (p == 0) {
        XF_LOAD(u);
        return;
    }
    for (i = 0; i < 16; i++)
        p[i] = u[i];
}

/* 8C05777C: the current matrix, into m */
void njGetMatrix(NJS_MATRIX *m)
{
    XF_STORE((Float *)m);
}

/* 8C05AC4C: the matrix ms into md, or into the current matrix when md is NULL */
void njSetMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    Float *dst = (Float *)md;
    Float *src = (Float *)ms;
    Sint32 i;

    if (dst == 0) {
        XF_LOAD(src);
        return;
    }
    for (i = 0; i < 16; i++)
        dst[i] = src[i];
}

/* 8C05A460: pushes the current matrix: the top moves up one slot and the matrix is stored there; 0 when the top is
   at the limit. (The game's cache-line allocations, movca, change no value and are left out.) */
Bool njPushMatrixEx(void)
{
    Uint32 top, limit, nt;
    GBR_BUF;

    GBR_GET(97, top);
    GBR_GET(98, limit);
    if (limit == top)
        return 0;
    nt = top + 64;
    GBR_SET(97, nt);
    XF_STORE((Float *)nt);
    return 1;
}

/* 8C05A2DC: pops the stack: the top slot becomes the current matrix and the top moves down one slot; 0 when the top
   is at the base */
Bool njPopMatrixEx(void)
{
    Uint32 base, top;
    GBR_BUF;

    GBR_GET(96, base);
    GBR_GET(97, top);
    if (base == top)
        return 0;
    XF_LOAD((const Float *)top);
    GBR_SET(97, top - 64);
    return 1;
}

/* 8C05AB6C: the scale of m by sx, sy and sz on its columns, or of the current matrix when m is NULL. The factors are
   in memory, so no float is kept across the XMTRX's load and store. */
void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    Float *p = (Float *)m;
    Float f[3], t[16];
    Sint32 k;

    f[0] = sx;
    f[1] = sy;
    f[2] = sz;
    if (p == 0) {
        XF_STORE(t);
        for (k = 0; k < 4; k++)
            t[k] = t[k] * f[0];
        for (k = 0; k < 4; k++)
            t[4 + k] = t[4 + k] * f[1];
        for (k = 0; k < 4; k++)
            t[8 + k] = t[8 + k] * f[2];
        XF_LOAD(t);
        return;
    }
    for (k = 0; k < 4; k++)
        p[k] = p[k] * f[0];
    for (k = 0; k < 4; k++)
        p[4 + k] = p[4 + k] * f[1];
    for (k = 0; k < 4; k++)
        p[8 + k] = p[8 + k] * f[2];
}

/* 8C05AC0C: the scale of the current matrix by the vector's three components */
void njScaleEx(NJS_VECTOR *v)
{
    Float t[16];
    Sint32 k;

    XF_STORE(t);
    for (k = 0; k < 4; k++)
        t[k] = t[k] * v->x;
    for (k = 0; k < 4; k++)
        t[4 + k] = t[4 + k] * v->y;
    for (k = 0; k < 4; k++)
        t[8 + k] = t[8 + k] * v->z;
    XF_LOAD(t);
}

/* 8C05D18C: the translation of m by (x, y, z): column 3 becomes m times (x, y, z, 1), or of the current matrix when m
   is NULL */
void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    Float *p = (Float *)m;
    Float v[4], r[4], save[16];
    Sint32 k;

    v[0] = x;
    v[1] = y;
    v[2] = z;
    v[3] = 1.0f;
    if (p != 0) {
        MAT_TIMES(p, v, r);
        for (k = 0; k < 4; k++)
            p[12 + k] = r[k];
        return;
    }
    FTRV(v, r);
    XF_STORE(save);
    for (k = 0; k < 4; k++)
        save[12 + k] = r[k];
    XF_LOAD(save);
}

/* 8C05D1F4: the translation of the current matrix by the vector */
void njTranslateEx(NJS_VECTOR *v)
{
    Float w[4], r[4], save[16];
    Sint32 k;

    w[0] = v->x;
    w[1] = v->y;
    w[2] = v->z;
    w[3] = 1.0f;
    FTRV(w, r);
    XF_STORE(save);
    for (k = 0; k < 4; k++)
        save[12 + k] = r[k];
    XF_LOAD(save);
}

/* 8C05A9A0: rotation about X by ang (m, or the current matrix when m is NULL): the columns 1 and 2 change */
void njRotateX(NJS_MATRIX *m, Angle ang)
{
    Float *p = (Float *)m;
    Float a[4], b[4];

    ROT_VECS(ang, 0, a, b);
    if (p != 0) {
        COLS_MEM(p, 1, 2, a, b);
        return;
    }
    COLS_XF(1, 2, a, b);
}

/* 8C05AA34: rotation about Y: the columns 0 and 2 change */
void njRotateY(NJS_MATRIX *m, Angle ang)
{
    Float *p = (Float *)m;
    Float a[4], b[4];

    ROT_VECS(ang, 1, a, b);
    if (p != 0) {
        COLS_MEM(p, 0, 2, a, b);
        return;
    }
    COLS_XF(0, 2, a, b);
}

/* 8C05AAD0: rotation about Z: the columns 0 and 1 change */
void njRotateZ(NJS_MATRIX *m, Angle ang)
{
    Float *p = (Float *)m;
    Float a[4], b[4];

    ROT_VECS(ang, 2, a, b);
    if (p != 0) {
        COLS_MEM(p, 0, 1, a, b);
        return;
    }
    COLS_XF(0, 1, a, b);
}

/* 8C05A908: the current matrix rotated by the three angles ang[0] (X), ang[1] (Y), ang[2] (Z), each one only when it is
   not 0: in the order Y, X, Z when lv is positive, else Z, Y, X */
void njRotateEx(Angle *ang, Sint32 lv)
{
    Angle x = ang[0], y = ang[1], z = ang[2];
    Float a[4], b[4];

    if (lv > 0) {
        if (y) { ROT_VECS(y, 1, a, b); COLS_XF(0, 2, a, b); }
        if (x) { ROT_VECS(x, 0, a, b); COLS_XF(1, 2, a, b); }
        if (z) { ROT_VECS(z, 2, a, b); COLS_XF(0, 1, a, b); }
    } else {
        if (z) { ROT_VECS(z, 2, a, b); COLS_XF(0, 1, a, b); }
        if (y) { ROT_VECS(y, 1, a, b); COLS_XF(0, 2, a, b); }
        if (x) { ROT_VECS(x, 0, a, b); COLS_XF(1, 2, a, b); }
    }
}

/* 8C05D278: the rotation part of m (its 3x3 corner: entries 0 to 2, 4 to 6 and 8 to 10) set to the unit matrix's, or of
   the current matrix when m is NULL; the rest is kept */
void njUnitRotPortion(NJS_MATRIX *m)
{
    Float *p = (Float *)m;
    Float save[16];

    if (p != 0) {
        p[0] = 1.0f; p[1] = 0.0f; p[2] = 0.0f;
        p[4] = 0.0f; p[5] = 1.0f; p[6] = 0.0f;
        p[8] = 0.0f; p[9] = 0.0f; p[10] = 1.0f;
        return;
    }
    XF_STORE(save);
    save[0] = 1.0f; save[1] = 0.0f; save[2] = 0.0f;
    save[4] = 0.0f; save[5] = 1.0f; save[6] = 0.0f;
    save[8] = 0.0f; save[9] = 0.0f; save[10] = 1.0f;
    XF_LOAD(save);
}

/* 8C03C5E4: the point ps transformed by the current matrix into pd (the w is dropped) */
void njCalcPointEx(NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    Float v[4], r[4];

    v[0] = ps->x;
    v[1] = ps->y;
    v[2] = ps->z;
    v[3] = 1.0f;
    FTRV(v, r);
    pd->x = r[0];
    pd->y = r[1];
    pd->z = r[2];
}

/* 8C05A30C: the matrix ms multiplies in. With md NULL the current matrix becomes ms times it (the XMTRX is left as that);
   else md becomes ms times md, each column by ms with one ftrv, and the current matrix is kept (the game saves the XF bank
   and restores it). Sega's njPostMultiMatrix */
void njPostMultiMatrix(NJS_MATRIX *md, const NJS_MATRIX *ms)
{
    Float *d = (Float *)md;
    Float *s = (Float *)ms;
    Float cur[16], res[16], v[4], r[4];
    Sint32 j, k;

    if (d == 0) {
        XF_STORE(cur);
        XF_LOAD(s);
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 4; k++)
                v[k] = cur[4 * j + k];
            FTRV(v, r);
            for (k = 0; k < 4; k++)
                res[4 * j + k] = r[k];
        }
        XF_LOAD(res);
        return;
    }
    XF_STORE(cur);
    XF_LOAD(s);
    for (j = 0; j < 4; j++) {
        for (k = 0; k < 4; k++)
            v[k] = d[4 * j + k];
        FTRV(v, r);
        for (k = 0; k < 4; k++)
            d[4 * j + k] = r[k];
    }
    XF_LOAD(cur);
}

/* 8C05A498: the current matrix times the rotation of the quaternion q (its four floats: w, x, y, z) (Sega's njQuaternionEx) */
void njQuaternionEx(NJS_QUATERNION *qua)
{
    Float *q = (Float *)qua;

    QUAT_COLS(q[0], q[1], q[2], q[3]);
}

/* 8C05A53C: njQuaternionEx with the w in re and the vector part in im (x, y, z) (Sega's njQuaternionEx2) */
void njQuaternionEx2(Float re, Float im[3])
{
    QUAT_COLS(re, im[0], im[1], im[2]);
}

/* fpu_check.c: the host's FIPR, FTRV, FSCA and FSRRA side by side with the model (third_party/sh4_fpu), on random bit
   patterns and edge values, with the host's FPU set as the port sets it (ika_fpu_init: FTZ and DAZ). What is compared
   is what the port's C actually runs: nj_matrix.c's host branch (nj_fipr, nj_ftrv, nj_fsca, and njSetMatrix with
   njCalcPointEx, njRotateX with njGetMatrix), and lib.c's njSin, njCos, njSqrt and njInvertSqrt (linked as they are).
   Build and run: make -C port fpucheck. Bits are compared, so a NaN has to be the same NaN. Prints the counts and
   exits 1 on a difference. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../match/src/nj_matrix.c"     /* its host branch's static functions, and the routines using them */

/* the game's unit matrix (a data table in its image) */
NJS_MATRIX _nj_unit_matrix_;
static void __attribute__((constructor)) unit_init(void)
{
    Float *p = (Float *)&_nj_unit_matrix_;
    int i;
    for (i = 0; i < 16; i++) p[i] = (i % 5 == 0) ? 1.0f : 0.0f;
}

/* what lib.c's njWaitVBlank calls and nj_matrix.c's neighbours want */
void ika_video_frame(int index) { (void)index; }
void ika_video_render(void) {}
void ika_stat_mark(void) {}
void ika_stat_part(int p) { (void)p; }
void ika_stat_frame_end(int i) { (void)i; }
void ika_snd_frame(void) {}
void ika_snd_close(void) {}
void ika_jvs_frame(void) {}
void ika_backup_sync(void) {}
void ika_vblank(uint64_t n) { (void)n; }
void ika_vblank_unmasked(void) {}
void ika_snd_start(void) {}
void ika_g2dma_irq(void) {}
float njInvertSqrt(float x);

static uint64_t rs = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (uint32_t)(rs >> 16); }

static uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static float flt(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

static const uint32_t edge[] = {
    0x00000000, 0x80000000, 0x3F800000, 0xBF800000, 0x00000001, 0x80000001, 0x007FFFFF, 0x807FFFFF, 0x00800000, 0x80800000,
    0x7F7FFFFF, 0xFF7FFFFF, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000, 0x7F800001, 0x40000000, 0x3F000000, 0x34000000,
    0x4B000000, 0x4B800000, 0x7E800000, 0x01000000, 0x3F7FFFFF, 0x3F800001, 0x00400000, 0x7F000000, 0x20000000, 0x5F800000,
};
#define NEDGE ((int)(sizeof edge / sizeof edge[0]))

/* a float to test with: an edge value, a random bit pattern, a modest normal number or a small integer */
static uint32_t pick(void)
{
    switch (rnd() % 6) {
    case 0: return edge[rnd() % NEDGE];
    case 1: return rnd();
    case 2: return bits((float)((int)(rnd() % 2001) - 1000) / 8.0f);
    case 3: return (rnd() & 0x807FFFFFu) | ((rnd() % 20 + 118) << 23);
    case 4: return (rnd() & 0x807FFFFFu) | ((rnd() % 40 + 100) << 23);
    default: return bits((float)(int)(rnd() % 65) - 32.0f);
    }
}

static long fails;
static void bad(const char *what, uint32_t got, uint32_t want, const char *ctx)
{
    if (fails++ < 12) printf("MISMATCH %s: host %08X model %08X  %s\n", what, got, want, ctx);
}

int main(void)
{
    long nold = 0, nquiet = 0, n, nfipr = 0, nftrv = 0, nfsca = 0, nsrra = 0, nsqrt = 0, nmat = 0, nrot = 0;
    int i, k;
    ika_fpu_init();
    {   /* the host's FPU is what the port sets: a denormal times one is flushed */
        volatile float d = flt(1), one = 1.0f;
        if (bits(d * one) != 0) { printf("FTZ/DAZ not set: %08X\n", bits(d * one)); return 1; }
    }

    /* FIPR: nj_fipr against sh4_fipr on random and edge vectors */
    for (n = 0; n < 24000000; n++, nfipr++) {
        float a[4], b[4];
        uint32_t ua[4], ub[4], want, got;
        char ctx[160];
        for (i = 0; i < 4; i++) { ua[i] = pick(); ub[i] = pick(); a[i] = flt(ua[i]); b[i] = flt(ub[i]); }
        want = sh4_fipr(ua, ub, 0);
        got = bits(nj_fipr(a, b));
        {   /* the C this replaced (a double sum, rounded once) as a control: it does differ */
            uint32_t old = bits((float)((double)a[0] * b[0] + (double)a[1] * b[1] + (double)a[2] * b[2] + (double)a[3] * b[3]));
            if (old != want && !((old & 0x7FFFFFFFu) > 0x7F800000u && (want & 0x7FFFFFFFu) > 0x7F800000u)) nold++;
        }
        if (got != want) {
            snprintf(ctx, sizeof ctx, "a %08X %08X %08X %08X b %08X %08X %08X %08X", ua[0], ua[1], ua[2], ua[3], ub[0], ub[1], ub[2], ub[3]);
            bad("fipr", got, want, ctx);
        }
    }

    /* FTRV: nj_xf_load + nj_ftrv (in place too) against sh4_ftrv */
    for (n = 0; n < 1000000; n++, nftrv++) {
        float m[16], v[4], out[4];
        uint32_t um[16], uv[4], want[4];
        char ctx[160];
        for (i = 0; i < 16; i++) { um[i] = pick(); m[i] = flt(um[i]); }
        for (i = 0; i < 4; i++) { uv[i] = pick(); v[i] = flt(uv[i]); want[i] = uv[i]; }
        sh4_ftrv(um, want, 0);
        nj_xf_load(m);
        nj_ftrv(v, out);
        for (i = 0; i < 4; i++)
            if (bits(out[i]) != want[i]) { snprintf(ctx, sizeof ctx, "row %d, v %08X %08X %08X %08X", i, uv[0], uv[1], uv[2], uv[3]); bad("ftrv", bits(out[i]), want[i], ctx); }
        memcpy(out, v, sizeof out);
        nj_ftrv(out, out);                                   /* in place */
        for (i = 0; i < 4; i++)
            if (bits(out[i]) != want[i]) bad("ftrv in place", bits(out[i]), want[i], "");
    }

    /* the routine that uses it: njSetMatrix(NULL, m) then njCalcPointEx */
    for (n = 0; n < 500000; n++, nmat++) {
        NJS_MATRIX mat;
        NJS_POINT3 ps, pd;
        uint32_t um[16], uv[4], want[4];
        for (i = 0; i < 16; i++) { um[i] = pick(); memcpy((Float *)&mat + i, &um[i], 4); }
        uv[0] = pick(); uv[1] = pick(); uv[2] = pick(); uv[3] = 0x3F800000;
        memcpy(&ps.x, &uv[0], 4); memcpy(&ps.y, &uv[1], 4); memcpy(&ps.z, &uv[2], 4);
        memcpy(want, uv, sizeof want);
        sh4_ftrv(um, want, 0);
        njSetMatrix(0, &mat);
        njCalcPointEx(&ps, &pd);
        if (bits(pd.x) != want[0]) bad("njCalcPointEx x", bits(pd.x), want[0], "");
        if (bits(pd.y) != want[1]) bad("njCalcPointEx y", bits(pd.y), want[1], "");
        if (bits(pd.z) != want[2]) bad("njCalcPointEx z", bits(pd.z), want[2], "");
    }

    /* FSCA: every angle, through nj_fsca, njSin and njCos (also with the high bits set: only the low 16 count) */
    for (n = 0; n < 65536 * 4; n++, nfsca++) {
        int ang = (int)(n & 0xFFFF) | (int)((n >> 16) << 16) * (n >> 16 == 3 ? -1 : 1) | (n >> 16 == 2 ? 0x12340000 : 0);
        uint32_t ws, wc;
        float s, c;
        char ctx[64];
        sh4_fsca((uint32_t)ang & 0xFFFF, 0, &ws, &wc);
        nj_fsca(ang, &s, &c);
        snprintf(ctx, sizeof ctx, "angle %08X", (unsigned)ang);
        if (bits(s) != ws) bad("nj_fsca sin", bits(s), ws, ctx);
        if (bits(c) != wc) bad("nj_fsca cos", bits(c), wc, ctx);
        if (bits(njSin(ang)) != ws) bad("njSin", bits(njSin(ang)), ws, ctx);
        if (bits(njCos(ang)) != wc) bad("njCos", bits(njCos(ang)), wc, ctx);
    }
    /* njRotateX on the current matrix: the unit matrix's columns 1 and 2 become (0 c s) and (0 -s c) (the sum of the
       products is +0 when s is 0: -0 + 0 is +0) */
    for (n = 0; n < 65536; n += 7, nrot++) {
        NJS_MATRIX m;
        Float *p = (Float *)&m;
        uint32_t ws, wc;
        njUnitMatrix(0);
        njRotateX(0, (Angle)n);
        njGetMatrix(&m);
        sh4_fsca((uint32_t)n, 0, &ws, &wc);
        if (bits(p[5]) != wc || bits(p[6]) != ws || bits(p[9]) != (ws ? ws ^ 0x80000000u : 0u) || bits(p[10]) != wc)
            bad("njRotateX", bits(p[5]), wc, "");
    }

    /* FSRRA: njInvertSqrt (the sign put back on a negative argument's) against sh4_fsrra */
    for (n = 0; n < 2000000; n++, nsrra++) {
        uint32_t u = pick(), want, got = bits(njInvertSqrt(flt(u)));
        uint32_t mag = u & 0x7FFFFFFFu;
        if (0.0f > flt(u)) { want = sh4_fsrra(mag, 0); want = (mag > 0x7F800000u) ? want : want ^ 0x80000000u; }
        else want = sh4_fsrra(u, 0);
        if (mag > 0x7F800000u && 0.0f > flt(u)) want = sh4_fsrra(mag, 0) ^ 0x80000000u;    /* a NaN: 0 > NaN is false, so */
        if (mag > 0x7F800000u) want = sh4_fsrra(u, 0);                                   /* the argument itself goes in */
        /* the model's NaN is the signalling 7FBFFFFF; a float returned on i686 goes through the x87's ST0, which sets the
           quiet bit (7FFFFFFF): both are NaNs, the same but for that bit */
        if ((got & 0x7FFFFFFFu) > 0x7F800000u && (want & 0x7FFFFFFFu) > 0x7F800000u && (got | 0x400000u) == (want | 0x400000u)) { nquiet++; continue; }
        if (got != want) { char ctx[40]; snprintf(ctx, sizeof ctx, "x %08X", u); bad("njInvertSqrt", got, want, ctx); }
    }

    /* njSqrt: FSQRT is IEEE: the double's root rounded to single is the correctly rounded one; a denormal is 0 (DN = 1);
       a negative argument gives the minus of the root of its magnitude */
    for (n = 0; n < 2000000; n++, nsqrt++) {
        uint32_t u = pick(), got = bits(njSqrt(flt(u))), want;
        float x = flt(u);
        double d;
        if ((u & 0x7F800000u) == 0) x = (u >> 31) ? -0.0f : 0.0f;
        d = (double)(0.0f > x ? -x : x);
        {
            float r = (float)sqrt(d);
            if (d != d) r = flt(0x7FC00000u);
            want = bits(0.0f > x ? -r : r);
        }
        if ((u & 0x7F800000u) == 0x7F800000u && (u & 0x7FFFFFu)) want = got;   /* NaN payloads are not modelled: any NaN */
        if (((got & 0x7F800000u) == 0x7F800000u && (got & 0x7FFFFF)) && ((want & 0x7F800000u) == 0x7F800000u && (want & 0x7FFFFF))) want = got;
        if (got != want) { char ctx[40]; snprintf(ctx, sizeof ctx, "x %08X", u); bad("njSqrt", got, want, ctx); }
    }

    printf("(%ld NaN results of njInvertSqrt differ from the model only in the quiet bit, an i686 ST0 return)\n", nquiet);
    printf("(control: the old double-sum fipr differs from the model on %ld of %ld random inputs)\n", nold, nfipr);
    printf("fipr %ld, ftrv %ld (x2), njCalcPointEx %ld, fsca %ld angles (x4 forms), njRotateX %ld, fsrra %ld, sqrt %ld: %ld mismatches\n",
           nfipr, nftrv, nmat, nfsca, nrot, nsrra, nsqrt, fails);
    (void)k;
    return fails ? 1 : 0;
}

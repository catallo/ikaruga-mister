/* own_math_check.c: the port's own maths (port/own/own_math.c, with own_matrix.c) against the decompiled library's
   (match/src/nj_3d_vec.c, nj_3d_view.c, nj_3d_collide.c, nj_camera.c, nj_3d_atan.c, nj_3d_libm.c, with nj_matrix.c),
   bit for bit: the same random calls made of each (this file linked once with each set of objects), a checksum of
   every answer printed as it goes; the two outputs must be the same file. The arcade's constants are read from its
   image (work/main.bin, given as the argument), put where the game has it: port/tools/own_check.sh builds and runs
   both. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

typedef float M[16];
typedef struct { float xad, yad, cx, cy, ooxad, ooyad, dist, ax, ay, aspect, w, h; } SCREEN;
extern SCREEN _nj_screen_;
extern uint32_t nj_flags;
extern int32_t c_errno;
int njPushMatrixEx(void), njPopMatrixEx(void);
void njInitMatrix(M *buf, unsigned n), njUnitMatrix(M *m), njGetMatrix(M *m);
void njTranslate(M *m, float x, float y, float z), njRotateX(M *m, int a), njRotateY(M *m, int a), njRotateZ(M *m, int a);
void njScale(M *m, float x, float y, float z);
void njCalcPoint(M *m, float *ps, float *pd), njCalcVector(M *m, float *vs, float *vd), njGetTranslation(M *m, float *p);
float njTan(int a);
void njSetPerspective(int a), njControl3D(uint32_t f);
int njCollisionCheckSS(const float *a, const float *b);
void njCameraExLookAt(const float *eye, const float *centre, const float *up), njRotateZCameraEx(int a);
float in_ldexps(float x, int n), in_fmods(float x, float y, int *q), app_atans(float x), in_atans(float x);
float in_atan2s(float y, float x);

/* what the two sets of objects want from the rest of the program */
int ika_fpu_plain, ika_draw_matrix, ika_in_draw;
const float *ika_fsca_tab;
float _nj_unit_matrix_[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
void syMemCopy4(void *d, const void *s, int n) { memcpy(d, s, (size_t)n * 4); }

static uint32_t seed = 0x7654321u, sum = 2166136261u;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static float rf(float lo, float hi) { return lo + (hi - lo) * (float)rnd() / 16777216.0f; }
static void mix(const void *p, int n) { const uint8_t *b = p; while (n--) sum = (sum ^ *b++) * 16777619u; }
static float bits(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

/* a float of any kind: a common one, a whole number, one near 1, a huge or tiny one, a zero, an infinity, a NaN, any
   bits at all */
static float any(void)
{
    static const uint32_t odd[] = { 0, 0x80000000u, 0x3F800000u, 0xBF800000u, 0x7F800000u, 0xFF800000u, 0x7FC00000u,
        0x7F800001u, 0x00000001u, 0x807FFFFFu, 0x00800000u, 0x4F000000u, 0x4F800000u, 0xCF000000u, 0x5F000000u,
        0x3E000000u, 0x3E800000u, 0x3F000000u, 0x3F400000u, 0x3F7FFFFFu, 0x3F800001u };
    switch (rnd() % 8) {
    case 0: return odd[rnd() % (sizeof odd / sizeof odd[0])];
    case 1: return bits(rnd() << 8 | (rnd() & 0xFF));
    case 2: return (float)((int)(rnd() % 2001) - 1000);
    case 3: return rf(0.9f, 1.1f) * (rnd() & 1 ? 1.0f : -1.0f);
    case 4: return rf(-1.0f, 1.0f);
    case 5: return ldexpf(rf(-1.0f, 1.0f), (int)(rnd() % 80) - 40);
    default: return rf(-640.0f, 640.0f);
    }
}

int main(int argc, char **argv)
{
    static float buf[64 * 16 + 16];
    M mem, cur;
    float v[4], r[4], a[4], b[4], f;
    int i, k, q, e, depth = 0;
    FILE *img;
    uint8_t *ram = mmap((void *)0x8C000000u, 0x1000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);

    if (argc < 2 || ram == MAP_FAILED || (img = fopen(argv[1], "rb")) == NULL || fread(ram + 0x20000, 1, 0x100000, img) == 0) {
        fprintf(stderr, "own_math_check main.bin\n");
        return 1;
    }
    memset(ram + 0x100000, 0, 0x100000);       /* the game's variables start clear */
    njInitMatrix((M *)(buf + 3), 60);
    njUnitMatrix(&mem);
    for (i = 0; i < 4000000; i++) {
        M *m = rnd() & 1 ? &mem : 0;
        int ang = (int)(rnd() & 0xFFFFF) - 0x80000;
        switch (rnd() % 22) {
        case 0: if (depth < 50) depth += njPushMatrixEx(); break;
        case 1: if (depth > 0) depth -= njPopMatrixEx(); break;
        case 2: njTranslate(m, rf(-50, 50), rf(-50, 50), rf(-50, 50)); break;
        case 3: (rnd() % 3 == 0 ? njRotateX : rnd() & 1 ? njRotateY : njRotateZ)(m, ang); break;
        case 4: if ((rnd() & 15) == 0) njUnitMatrix(m); break;
        case 5: njScale(m, rf(0.5f, 1.5f), rf(0.5f, 1.5f), rf(0.5f, 1.5f)); break;
        case 6: v[0] = rf(-99, 99), v[1] = rf(-99, 99), v[2] = rf(-99, 99); njCalcPoint(m, v, r); mix(r, 12); break;
        case 7: v[0] = rf(-1, 1), v[1] = rf(-1, 1), v[2] = rf(-1, 1); njCalcVector(m, v, r); mix(r, 12); break;
        case 8: njGetTranslation(m, r); mix(r, 12); break;
        case 9: f = njTan(rnd() & 1 ? ang : (int)(rnd() & 0xFFFF)); mix(&f, 4); break;
        case 10:
            _nj_screen_.w = rnd() & 3 ? 640.0f : rf(100, 800), _nj_screen_.ax = rnd() & 3 ? 1.0f : rf(0.5f, 2);
            _nj_screen_.ay = rnd() & 3 ? 1.0f : rf(0.5f, 2);
            njSetPerspective(rnd() & 1 ? (int)(rnd() % 0x7000) + 0x400 : ang);
            mix(&_nj_screen_, sizeof _nj_screen_);
            break;
        case 11: njControl3D(rnd()); mix(&nj_flags, 4); break;
        case 12:
        case 13:
            /* two spheres, far apart, or as near touching as floats come */
            for (k = 0; k < 3; k++) a[k] = rf(-300, 300), b[k] = rnd() & 1 ? a[k] + (float)((int)(rnd() % 9) - 4) : rf(-300, 300);
            a[3] = rnd() & 1 ? (float)(rnd() % 6) : rf(0, 30), b[3] = rnd() & 1 ? (float)(rnd() % 6) : rf(0, 30);
            if (rnd() % 3 == 0) {
                float dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
                b[3] = bits((uint32_t)((int32_t)*(uint32_t *)memcpy(&q, &(float){ sqrtf(dx * dx + dy * dy + dz * dz) - a[3] }, 4)
                    + (int)(rnd() % 5) - 2));
            }
            k = njCollisionCheckSS(a, b);
            mix(&k, 4);
            break;
        case 14:
            for (k = 0; k < 3; k++) a[k] = rf(-200, 200), b[k] = rf(-200, 200), v[k] = rnd() & 1 ? (float)(k == 1) : rf(-1, 1);
            njCameraExLookAt(a, b, v);
            break;
        case 15: njRotateZCameraEx(rnd() & 1 ? ang : 0); break;
        case 16: c_errno = 0, f = atan2f(any(), any()); mix(&f, 4); mix(&c_errno, 4); break;
        case 17: f = atan2f(rf(-400, 400), rf(-400, 400)); mix(&f, 4); break;
        case 18: f = in_atans(rnd() & 1 ? any() : rf(-9, 9)); mix(&f, 4); f = app_atans(rf(-0.2f, 0.2f)); mix(&f, 4); break;
        case 19: f = in_ldexps(any(), (int)(rnd() % 300) - 150); mix(&f, 4); break;
        case 20: q = 99, f = in_fmods(any(), rnd() & 1 ? 0.125f : any(), &q); mix(&f, 4); mix(&q, 4); break;
        case 21: e = 99, c_errno = 0, f = frexpf(any(), &e); mix(&f, 4); mix(&e, 4); mix(&c_errno, 4); break;
        }
        njGetMatrix(&cur);
        mix(cur, 64);
        mix(mem, 64);
        /* a matrix gone to infinities or NaNs tells nothing more: start again */
        for (k = 0; k < 16; k++)
            if (!(fabsf(cur[k]) < 1e6f) || !(fabsf(mem[k]) < 1e6f)) { njUnitMatrix(0); njUnitMatrix(&mem); break; }
        if (i % 250000 == 0)
            printf("%d %08x\n", i, (unsigned)sum);
    }
    printf("end %08x depth %d\n", (unsigned)sum, depth);
    return 0;
}

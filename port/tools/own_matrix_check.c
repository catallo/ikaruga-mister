/* own_matrix_check.c: the port's own matrix library (port/own/own_matrix.c) against the decompiled one
   (match/src/nj_matrix.c), bit for bit: the same random calls made of each (this file linked once with each object),
   a checksum of the current matrix, a matrix in memory and every answer printed as it goes; the two outputs must be
   the same file.
     gcc -m32 -msse2 -mfpmath=sse -O1 port/tools/own_matrix_check.c port/build_pc/c/nj_matrix.o -o /tmp/mc_a -lm
     gcc -m32 -msse2 -mfpmath=sse -O1 port/tools/own_matrix_check.c port/build_pc_own/own/own_matrix.o -o /tmp/mc_b -lm
     /tmp/mc_a > a.txt; /tmp/mc_b > b.txt; cmp a.txt b.txt */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef float M[16];
int njPushMatrixEx(void), njPopMatrixEx(void);
void njInitMatrix(M *buf, unsigned n), njUnitMatrix(M *m), njGetMatrix(M *m), njSetMatrix(M *md, M *ms);
void njScale(M *m, float x, float y, float z), njScaleEx(float *v), njTranslate(M *m, float x, float y, float z);
void njTranslateEx(float *v), njRotateX(M *m, int a), njRotateY(M *m, int a), njRotateZ(M *m, int a);
void njRotateEx(int *ang, int lv), njUnitRotPortion(M *m), njCalcPointEx(float *ps, float *pd);
void njPostMultiMatrix(M *md, const M *ms), njQuaternionEx(float *q), njQuaternionEx2(float re, float *im);

/* what the two objects want from the rest of the program */
int ika_fpu_plain, ika_draw_matrix, ika_in_draw;
const float *ika_fsca_tab;
float _nj_unit_matrix_[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
void syMemCopy4(void *d, const void *s, int n) { memcpy(d, s, (size_t)n * 4); }

static uint32_t seed = 0x1234567u, sum = 2166136261u;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static float rf(float lo, float hi) { return lo + (hi - lo) * (float)rnd() / 16777216.0f; }
static void mix(const void *p, int n) { const uint8_t *b = p; while (n--) sum = (sum ^ *b++) * 16777619u; }

int main(void)
{
    static float buf[64 * 16 + 16];
    M mem, cur, other;
    float v[4], r[4];
    int ang[3], i, k, depth = 0;

    njInitMatrix((M *)(buf + 3), 60);
    njUnitMatrix(&mem);
    for (i = 0; i < 3000000; i++) {
        M *m = rnd() & 1 ? &mem : 0;
        int a = (int)(rnd() & 0xFFFFF) - 0x80000;
        switch (rnd() % 19) {
        case 0: if (depth < 50) depth += njPushMatrixEx(); break;
        case 1: if (depth > 0) depth -= njPopMatrixEx(); break;
        case 2: njTranslate(m, rf(-50, 50), rf(-50, 50), rf(-50, 50)); break;
        case 3: v[0] = rf(-9, 9), v[1] = rf(-9, 9), v[2] = rf(-9, 9); njTranslateEx(v); break;
        case 4: njRotateX(m, a); break;
        case 5: njRotateY(m, a); break;
        case 6: njRotateZ(m, a); break;
        case 7: for (k = 0; k < 3; k++) ang[k] = rnd() & 3 ? (int)(rnd() & 0xFFFF) : 0; njRotateEx(ang, (int)(rnd() & 1)); break;
        case 8: njScale(m, rf(0.5f, 1.5f), rf(0.5f, 1.5f), rf(0.5f, 1.5f)); break;
        case 9: v[0] = rf(0.7f, 1.3f), v[1] = rf(0.7f, 1.3f), v[2] = rf(0.7f, 1.3f); njScaleEx(v); break;
        case 10: v[0] = rf(-99, 99), v[1] = rf(-99, 99), v[2] = rf(-99, 99); njCalcPointEx(v, r); mix(r, 12); break;
        case 11: njUnitRotPortion(m); break;
        case 12: njGetMatrix(&other); njPostMultiMatrix(m, (const M *)&mem); mix(other, 64); break;
        case 13: v[0] = rf(-1, 1), v[1] = rf(-1, 1), v[2] = rf(-1, 1), v[3] = rf(-1, 1); njQuaternionEx(v); break;
        case 14: v[0] = rf(-1, 1), v[1] = rf(-1, 1), v[2] = rf(-1, 1); njQuaternionEx2(rf(-1, 1), v); break;
        case 15: if ((rnd() & 31) == 0) njUnitMatrix(m); break;
        case 16: njGetMatrix(&other); njSetMatrix(rnd() & 1 ? &mem : 0, rnd() & 1 ? &mem : &other); break;
        default: break;
        }
        /* the matrices kept in a sane range: a long run of scales and products would end in infinities, which test
           nothing */
        njGetMatrix(&cur);
        for (k = 0; k < 16; k++)
            if (!(cur[k] > -1e6f && cur[k] < 1e6f) || !(mem[k] > -1e6f && mem[k] < 1e6f)) { njUnitMatrix(0); njUnitMatrix(&mem); break; }
        njGetMatrix(&cur);
        mix(cur, 64);
        mix(mem, 64);
        if (i % 250000 == 0) printf("%d %08x\n", i, sum);
    }
    printf("end %08x depth %d\n", sum, depth);
    return 0;
}

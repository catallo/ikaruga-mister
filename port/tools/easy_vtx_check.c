/* easy_vtx_check.c: port/include/easy_vtx_neon.h's vertex and light against the same sums in double (qemu-arm):
     arm-linux-gnueabihf-gcc -O2 -mfpu=neon -mfloat-abi=hard -static -Iport/include port/tools/easy_vtx_check.c -o /tmp/evc -lm
     qemu-arm /tmp/evc
   The reference makes the routine's own sums in single precision and divides truly: the screen's x and y within 1e-6
   of their size, 1/zn within 5e-7 of its own, the count of near vertices the same, the light within 2e-4. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "easy_vtx_neon.h"

static unsigned rnd_s = 12345;
static float rnd(float lo, float hi) { rnd_s = rnd_s * 1664525u + 1013904223u; return lo + (hi - lo) * (float)(rnd_s >> 8) / 16777216.0f; }

int main(void)
{
    int t, bad = 0, near_n = 0, near_ref = 0;
    double worst_xy = 0, worst_z = 0, worst_l = 0;
    for (t = 0; t < 2000000; t++) {
        float m[16], src[8], out[4], d[4], sc[4];
        float xad = rnd(200, 900), yad = rnd(200, 900), cx = 320, cy = 240, zn;
        EASY_XF xf;
        int k, special = t % 1000 == 0;
        for (k = 0; k < 16; k++) m[k] = rnd(-2, 2);
        m[12] = rnd(-500, 500), m[13] = rnd(-500, 500), m[14] = rnd(-3000, 10), m[3] = m[7] = m[11] = 0, m[15] = 1;
        for (k = 0; k < 8; k++) src[k] = rnd(-300, 300);
        for (k = 0; k < 4; k++) d[k] = rnd(-1, 1);
        if (special) m[2] = m[6] = m[10] = 0, m[14] = t % 3000 == 0 ? 0.0f : -1.0f;       /* zn 0, or exactly 1 */
        easy_xf_set(&xf, m, xad, yad, cx, cy);
        vst1q_f32(out, easy_xf_vertex(&xf, src));
        near_n += easy_xf_near(&xf);
        sc[0] = xad, sc[1] = yad, sc[2] = -1, sc[3] = 1;
        /* zn as the routine sums it (single, the same order), so the near test is the same question */
        zn = ((m[14] * sc[2] + m[2] * sc[2] * src[0]) + m[6] * sc[2] * src[1]) + m[10] * sc[2] * src[2];
        near_ref += !(zn > 1.0f);
        if (zn != 0.0f) {
            /* the routine's own sums (single, the same order), with the true divide in place of the estimate */
            volatile float px = ((m[12] * sc[0] + m[0] * sc[0] * src[0]) + m[4] * sc[0] * src[1]) + m[8] * sc[0] * src[2];
            volatile float py = ((m[13] * sc[1] + m[1] * sc[1] * src[0]) + m[5] * sc[1] * src[1]) + m[9] * sc[1] * src[2];
            double ooz = 1.0 / (double)zn, x = (double)px * ooz, y = (double)py * ooz;
            double ex = fabs(out[0] - (x + cx)) / (fabs(x) + fabs(cx));
            double ey = fabs(out[1] - (y + cy)) / (fabs(y) + fabs(cy));
            double ez = fabs(out[2] - ooz) / fabs(ooz);
            if (ex > worst_xy) worst_xy = ex;
            if (ey > worst_xy) worst_xy = ey;
            if (ez > worst_z) worst_z = ez;
            if (ex > 1e-6 || ey > 1e-6 || ez > 5e-7) {
                if (bad++ < 5) printf("bad: t %d zn %g out %g %g %g want %g %g %g\n", t, zn, out[0], out[1], out[2], x + cx, y + cy, ooz);
            }
        } else if (zn == 0.0f && !isinf(out[2])) {
            if (bad++ < 5) printf("bad: zn 0 gave 1/zn %g\n", out[2]);
        }
        {
            float l[2];
            double want = (double)d[0] * src[3] + (double)d[1] * src[4] + (double)d[2] * src[5] + d[3];
            if (want < d[3]) want = d[3];
            vst1_f32(l, easy_xf_light(vld1q_f32(d), src + 3));
            if (fabs(l[0] - want) > worst_l) worst_l = fabs(l[0] - want);
            if (fabs(l[0] - want) > 2e-4) { if (bad++ < 5) printf("bad light: %g want %g\n", l[0], want); }
        }
    }
    {   /* four at once: the same bits as one at a time, a lane a vertex, and the same count of near ones */
        int bad4 = 0;
        for (t = 0; t < 200000; t++) {
            float m[16], src[16], one[4][4], four[16];
            EASY_XF a, b;
            int k, v;
            for (k = 0; k < 16; k++) m[k] = rnd(-2, 2), src[k] = rnd(-300, 300);
            m[12] = rnd(-500, 500), m[13] = rnd(-500, 500), m[14] = rnd(-30, 10), m[3] = m[7] = m[11] = 0, m[15] = 1;
            easy_xf_set(&a, m, 640, 480, 320, 240);
            easy_xf_set(&b, m, 640, 480, 320, 240);
            for (v = 0; v < 4; v++) vst1q_f32(one[v], easy_xf_vertex(&a, src + 4 * v));
            {
                float32x4x4_t s = vld4q_f32(src);
                vst4q_f32(four, easy_xf_four(&b, s.val[0], s.val[1], s.val[2], s.val[3]));
            }
            for (v = 0; v < 4; v++)
                for (k = 0; k < 3; k++)
                    if (memcmp(&one[v][k], &four[4 * v + k], 4)) { if (bad4++ < 5) printf("bad four: t %d vertex %d word %d: %g and %g\n", t, v, k, one[v][k], four[4 * v + k]); }
            for (v = 0; v < 4; v++)
                if (memcmp(&src[4 * v + 3], &four[4 * v + 3], 4)) bad4++;
            if (easy_xf_near(&a) != easy_xf_near(&b)) { if (bad4++ < 5) printf("bad four: near %d and %d\n", easy_xf_near(&a), easy_xf_near(&b)); }
        }
        printf("easy_vtx_check: four at once: %d differ from one at a time\n", bad4);
        bad += bad4;
    }
    printf("easy_vtx_check: %d bad; worst x/y %.3g, 1/zn %.3g (relative), light %.3g; near %d (reference %d)\n", bad, worst_xy,
           worst_z, worst_l, near_n, near_ref);
    return bad != 0 || near_n != near_ref;
}

/* nj_cnk_simple_pnc.c: the Simple chunk model's near clip of one polygon triangle (njCnkSimplePolygonNearClip), the
   sibling of nj_cnk_nearclip.c's. A triangle of three 32-byte screen entries, not all in front of the plane where the
   distance zn is 1.0, is cut there and written as a strip of 3 or 4 blocks: a vertex with zn > 1.0 stays, and each edge
   that crosses the plane gets a vertex where it meets it. The triangle is dropped when nj_flags bit 16 is set, when all
   three are past one side of the screen, or when it faces away (the cross product of the view-space positions, times the
   winding's sign, over 0). A block is: word 0 the header, 1 to 3 x, y, 1/zn (1.0 for a cut vertex), 6 the intensity plus the
   ambient (at least the ambient; a cut vertex's interpolated). */
#include "sdk.h"
#include "nj_cnk_simple_pa.h"

/* 8C04D638: njCnkSimplePolygonNearClip(ambient, sign, a, b, c, out): returns the next block */
Uint32 *njCnkSimplePolygonNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *in[3];
    Float L[3][7];                      /* x, y, 1/zn, view x, view y, zn, the intensity */
    Float S[4][7];                      /* x, y, 1/zn (1.0 when cut), -, -, -, the intensity */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Float t, ox, oy, w, f0, f1, f2, f3;
    Float *p, *q;
    Sint32 i, n, oa, ob, oc, pin, qin;
    Uint32 o = (Uint32)out;
    volatile Uint32 *x;

    if (nj_flags & 0x10000)
        return out;
    SOUTCODE(oa, a);
    SOUTCODE(ob, b);
    SOUTCODE(oc, c);
    if (oa & ob & oc)
        return out;
    in[0] = a;
    in[1] = b;
    in[2] = c;
    for (i = 0; i < 3; i++) {
        Float *v = in[i];
        L[i][0] = v[1];
        L[i][1] = v[2];
        L[i][2] = v[3];
        L[i][5] = v[0];
        L[i][3] = (v[1] - cx) * v[0];
        L[i][4] = (v[2] - cy) * v[0];
        w = v[4] + ambient;
        if (ambient > w)
            w = ambient;
        L[i][6] = w;
    }
    /* the cross product of the view positions (the vertices' x, y and zn), the products of the last two terms not rounded */
    f0 = L[1][5] * L[0][4] - L[1][4] * L[0][5];
    f1 = L[1][3] * L[0][5] - L[1][5] * L[0][3];
    f2 = L[2][4] * f1;
    f2 = CNK_FMAC(f0, L[2][3], f2);
    f3 = L[1][4] * L[0][3] - L[1][3] * L[0][4];
    f2 = CNK_FMAC(f3, L[2][5], f2);
    if (f2 * sign > 0.0f)
        return out;
    n = 0;
    p = L[2];
    for (i = 0; i < 3; i++) {
        q = L[i];
        pin = !(p[5] > 1.0f);
        qin = !(q[5] > 1.0f);
        if (pin != qin) {
            t = (1.0f + -p[5]) / (q[5] - p[5]);
            ox = CNK_FMAC(t, q[3] - p[3], p[3]);
            oy = CNK_FMAC(t, q[4] - p[4], p[4]);
            S[n][0] = cx + ox;
            S[n][1] = cy + oy;
            S[n][2] = 1.0f;
            S[n][6] = CNK_FMAC(t, q[6] - p[6], p[6]);
            n++;
        }
        if (q[5] > 1.0f) {
            S[n][0] = q[0];
            S[n][1] = q[1];
            S[n][2] = q[2];
            S[n][6] = q[6];
            n++;
        }
        p = q;
    }
#define NC_BLOCK(S_, H) { \
    x = SQ_PTR(o); \
    x[0] = (H); x[1] = cnk_bits((S_)[0]); x[2] = cnk_bits((S_)[1]); x[3] = cnk_bits((S_)[2]); x[6] = cnk_bits((S_)[6]); \
    SQ_SEND(x); \
    o += 32; \
}
    NC_BLOCK(S[0], 0xE0000000);
    NC_BLOCK(S[1], 0xE0000000);
    if (n != 3)
        NC_BLOCK(S[3], 0xE0000000);
    NC_BLOCK(S[2], 0xF0000000);
#undef NC_BLOCK
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

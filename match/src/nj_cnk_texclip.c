/* nj_cnk_texclip.c: the near clip of Ninja's 3D textured polygon strip (njDrawTexture3DEx): njTextureClip3DP walks the
   screen vertices of njCalcPointT3DP (6 words each: colour, v, u, 1/zn, screen y, screen x) as triangles, writing the
   strip blocks of those that are fully in front of the near clip as they are, and giving those that cross it to
   njTextureNearClip3DP, which cuts the triangle at the near plane (in view space, with the colour interpolated by byte)
   and writes it as a strip of 3 or 4 vertices. A block's words are 0 the header (0xE0000000, 0xF0000000 for the last of a
   strip), 1 to 6 the vertex's words reversed (screen x, y, 1/zn, u, v, colour); word 7 is left. */
#include "sdk.h"
#include "nj_cnk.h"

/* the block at a: a vertex v (6 words) under the header h; the next block's address is a + 32 */
#define TEXCLIP_BLOCK(A, V, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[6] = ((Uint32 *)(V))[0]; x_[5] = ((Uint32 *)(V))[1]; x_[4] = ((Uint32 *)(V))[2]; \
    x_[3] = ((Uint32 *)(V))[3]; x_[2] = ((Uint32 *)(V))[4]; x_[1] = ((Uint32 *)(V))[5]; \
    x_[0] = (H); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C056FF0: njTextureNearClip3DP(a, b, c, out): the triangle a, b, c (screen vertices) cut at the near clip (zn at
   _nj_clip_.n_clip, where zn is 1 over the vertex's 1/zn); the vertices in front stay, each edge that crosses gets a vertex
   where it meets the plane (view x, y, u, v and the colour's four bytes interpolated, the product not rounded as fmac does,
   the screen position from the view one at the plane: x * xad / n_clip + cx, and 1/zn 1 / n_clip). The 3 or 4 vertices are
   written as strip blocks, in the order 0, 1, 3, 2 for 4. Returns the next block. */
Uint32 *njTextureNearClip3DP(Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *in[3];
    Float L[4][9];
    Uint32 slot[4][6];
    Float xad = _nj_screen_.xad, yad = _nj_screen_.yad, cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Float ooxad = _nj_screen_.ooxad, ooyad = _nj_screen_.ooyad;
    Float nclip = _nj_clip_.n_clip;
    Float inv, xs, ys, zn, t;
    Float pzn, pu, pv, py, px, czn, cu, cv, cyv, cxv;
    Float xi, yi, ui, vi, sx, sy;
    Float pa, pr, pg, pb, ca, cr, cg, cb;
    Uint32 pcol, ccol, col;
    Sint32 i, n = 0, ia, ir, ig, ib;
    Uint32 o = (Uint32)out;
    Float *v;

    in[0] = a;
    in[1] = b;
    in[2] = c;
    for (i = 0; i < 3; i++) {
        v = in[i];
        zn = 1.0f / v[3];
        ((Uint32 *)L[i])[0] = ((Uint32 *)v)[5];
        ((Uint32 *)L[i])[1] = ((Uint32 *)v)[4];
        ((Uint32 *)L[i])[2] = ((Uint32 *)v)[3];
        L[i][3] = (v[5] - cx) * zn * ooxad;
        L[i][4] = (v[4] - cy) * zn * ooyad;
        L[i][5] = zn;
        L[i][6] = v[2];
        L[i][7] = v[1];
        ((Uint32 *)L[i])[8] = ((Uint32 *)v)[0];
    }
    for (i = 0; i < 9; i++)
        L[3][i] = L[0][i];
    inv = 1.0f / nclip;
    xs = xad * inv;
    ys = yad * inv;
    pzn = L[0][5];
    pu = L[0][6];
    pv = L[0][7];
    py = L[0][4];
    px = L[0][3];
    pcol = ((Uint32 *)L[0])[8];
    for (i = 1; i < 4; i++) {
        v = L[i];
        czn = v[5];
        cu = v[6];
        cv = v[7];
        cyv = v[4];
        cxv = v[3];
        ccol = ((Uint32 *)v)[8];
        if ((pzn > nclip) != (czn > nclip)) {
            t = (nclip - pzn) / (czn - pzn);
            xi = CNK_FMAC(t, cxv - px, px);
            yi = CNK_FMAC(t, cyv - py, py);
            ui = CNK_FMAC(t, cu - pu, pu);
            vi = CNK_FMAC(t, cv - pv, pv);
            sx = CNK_FMAC(xi, xs, cx);
            sy = CNK_FMAC(yi, ys, cy);
            pa = (Float)(Sint32)((pcol >> 24) & 0xFF);
            pr = (Float)(Sint32)((pcol >> 16) & 0xFF);
            pg = (Float)(Sint32)((pcol >> 8) & 0xFF);
            pb = (Float)(Sint32)(pcol & 0xFF);
            ca = (Float)(Sint32)((ccol >> 24) & 0xFF);
            cr = (Float)(Sint32)((ccol >> 16) & 0xFF);
            cg = (Float)(Sint32)((ccol >> 8) & 0xFF);
            cb = (Float)(Sint32)(ccol & 0xFF);
            ia = (Sint32)CNK_FMAC(t, ca - pa, pa);
            ir = (Sint32)CNK_FMAC(t, cr - pr, pr);
            ig = (Sint32)CNK_FMAC(t, cg - pg, pg);
            ib = (Sint32)CNK_FMAC(t, cb - pb, pb);
            col = ((Uint32)ia << 24) | ((Uint32)ir << 16) | ((Uint32)ig << 8) | (Uint32)ib;
            slot[n][0] = col;
            slot[n][1] = cnk_bits(vi);
            slot[n][2] = cnk_bits(ui);
            slot[n][3] = cnk_bits(inv);
            slot[n][4] = cnk_bits(sy);
            slot[n][5] = cnk_bits(sx);
            n++;
        }
        if (czn > nclip) {
            slot[n][0] = ccol;
            slot[n][1] = cnk_bits(cv);
            slot[n][2] = cnk_bits(cu);
            slot[n][3] = ((Uint32 *)v)[2];
            slot[n][4] = ((Uint32 *)v)[1];
            slot[n][5] = ((Uint32 *)v)[0];
            n++;
        }
        pzn = czn;
        pu = cu;
        pv = cv;
        py = cyv;
        px = cxv;
        pcol = ccol;
    }
    TEXCLIP_BLOCK(o, slot[0], 0xE0000000);
    TEXCLIP_BLOCK(o, slot[1], 0xE0000000);
    if (n != 3)
        TEXCLIP_BLOCK(o, slot[3], 0xE0000000);
    TEXCLIP_BLOCK(o, slot[2], 0xF0000000);
    return (Uint32 *)o;
}

/* 8C056E50: njTextureClip3DP(buf, n, out): the strip of n screen vertices at buf as triangles (each three in a row): a
   vertex is in front when 0 < 1/zn < 1 / n_clip. A triangle all in front goes on the strip as it is (its first vertex
   when the strip is not begun, then each next one); one that is not ends the strip (the last vertex with the end header),
   and if any of its vertices is in front it is cut by njTextureNearClip3DP. The last vertex ends a strip that is begun.
   Returns the next block. */
Uint32 *njTextureClip3DP(Float *buf, Int n, Uint32 *out)
{
    Float *prev = buf;
    Float *cur = buf + 6;
    Float *next = buf + 12;
    Float *last = next;
    Float lim = 1.0f / _nj_clip_.n_clip;
    Uint32 o = (Uint32)out;
    Sint32 began = 0;
    Sint32 i, all;

    for (i = 2; i < n; i++) {
        next = buf + 6 * i;
        last = next;
        all = 1;
        if (!(prev[3] > 0.0f && lim > prev[3]))
            all = 0;
        else if (!(cur[3] > 0.0f && lim > cur[3]))
            all = 0;
        else if (!(next[3] > 0.0f && lim > next[3]))
            all = 0;
        if (all) {
            if (!began)
                TEXCLIP_BLOCK(o, prev, 0xE0000000);
            TEXCLIP_BLOCK(o, cur, 0xE0000000);
            began++;
        } else {
            if (began) {
                TEXCLIP_BLOCK(o, cur, 0xF0000000);
                began = 0;
            }
            if ((prev[3] > 0.0f && lim > prev[3]) || (cur[3] > 0.0f && lim > cur[3]) ||
                (next[3] > 0.0f && lim > next[3]))
                o = (Uint32)njTextureNearClip3DP(prev, cur, next, (Uint32 *)o);
        }
        prev = cur;
        cur = next;
    }
    if (began)
        TEXCLIP_BLOCK(o, last, 0xF0000000);
    return (Uint32 *)o;
}

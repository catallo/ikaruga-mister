/* nj_calc_line.c: Ninja's line vertices. njCalcLine2D (a 2D strip's segments, each made into two vertex blocks of the
   PVR's line buffer) and njCalcLine3DNearClip (one segment cut at the near plane, screen-mapped, made into the buffer)
   are the 2D and near-clip parts. The 3D strip's parts are njCalcPoint3DLine (its points, through the XMTRX to the
   screen, into the line buffer), njCalcLine3D (its segments, made from those points) and njCalcLine3DClip (one
   segment, made, cut at the near plane, or dropped). They write to the store queue at nj_vtx_write and advance it. The
   line's half-width is nj_line_r (nj_draw_line.c). */
#include "sdk.h"
#include "port_sq.h"
#include "nj_cnk_multi.h"
#include "nj_draw2d.h"

extern Float nj_line_r;                  /* 8C11EFB8: the line's width (njDrawLineExStart) */


/* 8C055DEC: the 2D line segments of a strip: n segments, the first from the point at vtx (two floats each) to the
   next, size bytes on (each segment reads its two ends, 16 bytes). Each segment makes two blocks of the buffer: the
   header 0xF0000000, the colour (the fr4 float's bits), and the four ends pushed to either side by the line's
   half-width, along the segment's normal. */
void njCalcLine2D(void *vtx, Float col, Sint32 n, Sint32 size)
{
    Uint8 *p = (Uint8 *)vtx;
    Uint32 *w = nj_vtx_write;
    Float c = col;
    Float r = nj_line_r;
    Sint32 i = n;

    do {
        Float *f = (Float *)p;
        Float x0 = f[0];
        Float y0 = f[1];
        Float x1 = f[2];
        Float y1 = f[3];
        Float dx = x1 - x0;
        Float dy = y1 - y0;
        Float inv = dx * dx + dy * dy;
        Float dxp, dyp;
        volatile Float *q;
        Uint32 *b1;

        CNK_FSRRA(inv);
        dxp = dx * r * inv;
        dyp = dy * r * inv;

        /* the game's pair stores (fschg: FMOV of register pairs, the even register at the lower address): block
           w holds eight words, block b1 its first four */
        q = (volatile Float *)SQ_PTR(w);
        *(volatile Uint32 *)&q[0] = 0xF0000000;
        q[1] = x0 + dyp;
        q[2] = y0 - dxp;
        q[3] = c;
        q[4] = x1 + dyp;
        q[5] = y1 - dxp;
        q[6] = c;
        q[7] = x1 - dyp;
        SQ_SEND(w);

        b1 = SQ_AFTER(w, 8);
        q = (volatile Float *)SQ_PTR(b1);
        q[0] = y1 + dxp;
        q[1] = c;
        q[2] = x0 - dyp;
        q[3] = y0 + dxp;
        SQ_SEND(b1);

        w = SQ_AFTER(w, 16);
        p += size;
    } while (--i != 0);
    nj_vtx_write = w;
}

/* 8C055F2C: the points of a 3D line strip (njCalcPoint3DLine: count points, 12 bytes each, from vtx). Each point goes
   through the XMTRX to view space (X, Y, Z, W): zn = -Z, the screen x is X * xad * (W / zn) + cx and the screen y is
   likewise with yad and cy. Each point's four words go to buf 16 bytes on: x, y, zn and W / zn (the game's pair stores).
   The game's movca.l (a cache line allocated at buf + 16, its word 0) changes no value and is left out, as in
   nj_matrix.c. Returns how many points have zn not above W: njDrawLine3DExSetStrip takes 0 as all the segments made, and
   fewer than the count as the segments clipped one by one. count is at least 1 (the game's loop runs once per point). */
Sint32 njCalcPoint3DLine(void *vtx, void *buf, Sint32 count)
{
    Float *p = (Float *)vtx;
    volatile Float *q = (volatile Float *)buf;
    Float xad = _nj_screen_.xad;
    Float yad = _nj_screen_.yad;
    Float cx = _nj_screen_.cx;
    Float cy = _nj_screen_.cy;
    Sint32 n = 0;
    Sint32 i;
#ifndef __MWERKS__
    CNK_XF_DECL
#endif

#ifndef __MWERKS__
    CNK_XF_GET();
#endif
    for (i = 0; i < count; i++) {
        Float v[4];
        Float zn, w, ooz;

        v[0] = p[0];
        v[1] = p[1];
        v[2] = p[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        zn = -v[2];
        w = v[3];
        ooz = w / zn;
        q[4 * i] = v[0] * xad * ooz + cx;
        q[4 * i + 1] = v[1] * yad * ooz + cy;
        q[4 * i + 2] = zn;
        q[4 * i + 3] = ooz;
        if (!(zn > w))
            n++;
        p += 3;
    }
    return n;
}

/* 8C055FA4: the segments of a 3D line strip (njCalcLine3D: n segments; segment k reads two points at buf + k * size,
   eight floats: the first's x, y, z, w and the second's x, y, z, w; z is not used). Each segment makes two blocks of
   the buffer, the same shape as njCalcLine2D's but with the points' w in the colour's places: the header 0xF0000000,
   the four ends pushed to either side by the line's half-width along the segment's normal (the normal taken with the
   screen's x and y). The width is nj_line_r. */
void njCalcLine3D(void *buf, Sint32 n, Sint32 size)
{
    Uint8 *p = (Uint8 *)buf;
    Uint32 *w = nj_vtx_write;
    Float r = nj_line_r;
    Sint32 i = n;

    do {
        Float *f = (Float *)p;
        Float x0 = f[0];
        Float y0 = f[1];
        Float w0 = f[3];
        Float x1 = f[4];
        Float y1 = f[5];
        Float w1 = f[7];
        Float dx = x1 - x0;
        Float dy = y1 - y0;
        Float inv = dy * dy + dx * dx;
        Float dxp, dyp;
        volatile Float *q;
        Uint32 *b1;

        CNK_FSRRA(inv);
        dxp = dx * inv * r;
        dyp = dy * inv * r;

        q = (volatile Float *)SQ_PTR(w);
        *(volatile Uint32 *)&q[0] = 0xF0000000;
        q[1] = x0 + dyp;
        q[2] = y0 - dxp;
        q[3] = w0;
        q[4] = x1 + dyp;
        q[5] = y1 - dxp;
        q[6] = w1;
        q[7] = x1 - dyp;
        SQ_SEND(w);

        b1 = SQ_AFTER(w, 8);
        q = (volatile Float *)SQ_PTR(b1);
        q[0] = y1 + dxp;
        q[1] = w1;
        q[2] = x0 - dyp;
        q[3] = y0 + dxp;
        SQ_SEND(b1);

        w = SQ_AFTER(w, 16);
        p += size;
    } while (--i != 0);
    nj_vtx_write = w;
}

void njCalcLine3DNearClip(Float *v);

/* 8C056060: one segment of a 3D line strip (njCalcLine3DClip, buf: the first point's x, y, z, w and the second's). The
   game tests the two points' z (1.0 > z): when the first is behind the near plane, the segment is cut (njCalcLine3DNearClip)
   if the second is in front, and dropped if not; when the first is in front, it is made whole (njCalcLine3D, one
   segment) if the second is in front too, and cut otherwise. */
void njCalcLine3DClip(void *buf)
{
    Float *v = (Float *)buf;

    if (1.0f > v[2]) {
        if (!(1.0f > v[6]))
            njCalcLine3DNearClip(v);
    } else if (!(1.0f > v[6])) {
        njCalcLine3D(buf, 1, 16);
    } else {
        njCalcLine3DNearClip(v);
    }
}

/* 8C056130: a segment cut at the near plane (its two ends: x, y, z, w of each, the second end's z and w in front or
   behind the plane), made into two blocks of the buffer: the ends are moved to the cut, mapped to the screen (the
   screen's centre and scale, _nj_screen_), and pushed to either side by the line's half-width */
void njCalcLine3DNearClip(Float *v)
{
    Uint32 *w = nj_vtx_write;
    volatile Float *q;
    Uint32 *b1;
    Float z0 = v[2];
    Float w0 = v[3];
    Float z1 = v[6];
    Float w1 = v[7];
    Float xa = (v[0] - _nj_screen_.cx) * z0 * _nj_screen_.ooxad;
    Float ya = (v[1] - _nj_screen_.cy) * z0 * _nj_screen_.ooyad;
    Float yb = (v[5] - _nj_screen_.cy) * z1 * _nj_screen_.ooyad;
    Float xb = (v[4] - _nj_screen_.cx) * z1 * _nj_screen_.ooxad;
    Float t, sx0, sy0, sx1, sy1, dx, dy, inv, dxp, dyp;

    if (1.0f < z0) {
        w1 = 1.0f;
        t = (1.0f - z1) / (z0 - z1);
        xb = t * (xa - xb) + xb;
        yb = t * (ya - yb) + yb;
    } else {
        t = (1.0f - z0) / (z1 - z0);
        xa = t * (xb - xa) + xa;
        ya = t * (yb - ya) + ya;
        w0 = 1.0f;
    }

    sx0 = _nj_screen_.xad * (xa * w0) + _nj_screen_.cx;
    sy0 = _nj_screen_.yad * (ya * w0) + _nj_screen_.cy;
    sx1 = _nj_screen_.xad * (xb * w1) + _nj_screen_.cx;
    sy1 = _nj_screen_.yad * (yb * w1) + _nj_screen_.cy;

    dx = sx1 - sx0;
    dy = sy1 - sy0;
    inv = dx * dx + dy * dy;
    CNK_FSRRA(inv);
    dyp = nj_line_r * dy * inv;
    dxp = nj_line_r * dx * inv;

    q = (volatile Float *)SQ_PTR(w);
    q[7] = sx1 - dyp;
    q[6] = w1;
    q[5] = sy1 - dxp;
    q[4] = sx1 + dyp;
    q[3] = w0;
    q[2] = sy0 - dxp;
    q[1] = sx0 + dyp;
    *(volatile Uint32 *)&q[0] = 0xF0000000;
    SQ_SEND(w);

    b1 = SQ_AFTER(w, 8);
    q = (volatile Float *)SQ_PTR(b1);
    q[3] = sy0 + dxp;
    q[2] = sx0 - dyp;
    q[1] = w1;
    q[0] = dxp + sy1;
    SQ_SEND(b1);

    nj_vtx_write = SQ_AFTER(w, 16);
}

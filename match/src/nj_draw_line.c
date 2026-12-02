/* nj_draw_line.c: Ninja's lines: the sprite-coloured line run's start (njDrawLineExStart, with its width kept at
   8C11EFB8) and end, the 2D line strip (njDrawLine2DExSetStrip) and the 3D line strip (njDrawLine3DExSetStrip), which
   make the lines' vertices from the strip's points (njCalcLine2D, njCalcLine3D, njCalcLine3DClip, njCalcPoint3DLine:
   the game's routines, called here). */
#include "sdk.h"
#include "nj_draw2d.h"

/* the routines these call (other files, or not yet ported) */
Uint32 *njStartVertexNonTexSpriteOpaque(Uint32 color);   /* 8C058524 */
Uint32 *njStartVertexNonTexSpriteTrans(Uint32 color);    /* 8C058594 */
void njCalcLine2D(void *vtx, Float col, Sint32 n, Sint32 size);   /* 8C055DEC (nj_calc_line.c); col is fr4 */
Sint32 njCalcPoint3DLine(void *vtx, void *buf, Sint32 count);   /* 8C055F2C: count points (two at a time) */
void njCalcLine3D(void *buf, Sint32 n, Sint32 size);     /* 8C055FA4 */
void njCalcLine3DClip(void *buf);                        /* 8C056060 */

extern void *_nj_vertex_buf_;        /* 8C11EB78 */
Float nj_line_r;                     /* 8C11EFB8: the line's width (njDrawLineExStart) */

/* 8C055EC0: starts a run of lines of one colour: opaque (Trans 0) or translucent; the width r is kept */
void njDrawLineExStart(Float r, Uint32 BaseColor, Sint32 Trans)
{
    if (Trans == 0) {
        njSetkmColorMode(0x80000);
        nj_vtx_write = njStartVertexNonTexSpriteOpaque(BaseColor);
    } else {
        njSetkmColorMode(0x2100000);
        nj_vtx_write = njStartVertexNonTexSpriteTrans(BaseColor);
    }
    nj_line_r = r;
}

/* 8C055F02: the line run ends (njEndVertex at the next block) */
void njDrawLineExEnd(void)
{
    njEndVertex((Uint32)nj_vtx_write);
}

/* 8C055EA4: the 2D line strip of Count points: njCalcLine2D over the Count - 1 segments, eight bytes a point; ooz is the
   lines' colour word, which njCalcLine2D takes in fr4 */
void njDrawLine2DExSetStrip(NJS_POINT2 *vtx, Float ooz, Sint32 Count)
{
    njCalcLine2D(vtx, ooz, Count - 1, 8);
}

/* 8C056264: the 3D line strip of Count points: the first point is made into a vertex of the buffer (njCalcPoint3DLine);
   when that is 0 all the segments are made (njCalcLine3D, sixteen bytes a vertex); when it is less than Count, the
   segments are made one by one and each clipped (njCalcLine3DClip); otherwise nothing is made */
void njDrawLine3DExSetStrip(NJS_POINT3 *vtx, Sint32 Count)
{
    Uint8 *buf = (Uint8 *)_nj_vertex_buf_;
    Sint32 r = njCalcPoint3DLine(vtx, buf, Count);
    Sint32 n;

    if (r == 0) {
        njCalcLine3D(buf, Count - 1, 16);
        return;
    }
    if (r < Count) {
        n = Count - 1;
        do {
            njCalcLine3DClip(buf);
            n--;
            buf += 16;
        } while (n != 0);
    }
}

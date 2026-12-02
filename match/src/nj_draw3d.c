/* nj_draw3d.c: Ninja's 3D polygons and textured strips written to the store queue: njDrawPolygon (n plain vertices as
   one strip), the ends of the polygon and textured strips, the textured strip's start (its PVR colour mode and buffer),
   and njDrawTexture3DExSetData, which transforms the vertices (njCalcPointT3DP) and writes them as the strip's blocks,
   or clips them (njTextureClip3DP) when one is at the near clip. The Start routines and the ends are as nj_draw2d.c's. */
#include "sdk.h"
#include "nj_draw2d.h"
#include "nj_cnk.h"

extern void *_nj_vertex_buf_;        /* 8C11EB78: the screen vertices (6 words each) */

/* 8C056310: count plain 3D vertices (x, y, z, colour: 4 words each) as one strip of 32-byte blocks, opaque (trans 0) or
   translucent: word 0 of a block the header (0xE0000000, 0xF0000000 for the last), 1 to 3 x, y, z, 6 the colour. count
   is at least 1; the run ends after the last block (njEndVertex). */
void njDrawPolygon(NJS_POLYGON_VTX *polygon, Int count, Int trans)
{
    Uint32 *in = (Uint32 *)polygon;
    Uint32 *blk;
    Sint32 i;

    if (trans == 0) {
        njSetkmColorMode(0x80002);
        blk = njStartVertexNonTexOpaque();
    } else {
        njSetkmColorMode(0x2100002);
        blk = njStartVertexNonTexTrans();
    }
    for (i = 0; i < count; i++, in += 4, blk += 8) {
        SQ_PTR(blk)[0] = (i == count - 1) ? 0xF0000000 : 0xE0000000;
        SQ_PTR(blk)[1] = in[0];
        SQ_PTR(blk)[2] = in[1];
        SQ_PTR(blk)[3] = in[2];
        SQ_PTR(blk)[6] = in[3];
        SQ_SEND(blk);
    }
    njEndVertex((Uint32)blk);
}

/* 8C056C34: the plain 3D run ends (njEndVertex at the next block) */
void njDrawPolygon3DExEnd(void)
{
    njEndVertex((Uint32)nj_vtx_write);
}

/* 8C0574C8: starts a textured 3D run: translucent when trans is 1, else opaque (the PVR colour mode, the buffer) */
void njDrawTexture3DExStart(Int trans)
{
    if (trans == 1) {
        njSetkmColorMode(0x210000A);
        nj_vtx_write = njStartVertexTexTrans();
    } else {
        njSetkmColorMode(0x8000A);
        nj_vtx_write = njStartVertexTexOpaque();
    }
}

/* 8C057510: count textured vertices p (x, y, z, u, v, colour: 6 words each) are transformed into the screen vertex
   buffer (njCalcPointT3DP, with the screen's xad, yad, cx, cy). A vertex beyond the far clip ends it (nothing written).
   One at the near clip sends the strip to njTextureClip3DP, which writes it. Otherwise each vertex is one 32-byte block
   of the store queue, from the write pointer on: word 0 the header (0xE0000000, 0xF0000000 for the last), 1 to 6 the
   screen vertex's words 5 to 0, and 7 the screen's centre y (fr7, which the game's FMOV pairs store with the rest: the
   block's 8 words are the game's 4 double-register stores, FPSCR.SZ set). The write pointer ends after the last block. */
void njDrawTexture3DExSetData(NJS_TEXTURE_VTX *p, Int count)
{
    Sint32 ret = njCalcPointT3DP(_nj_screen_.xad, _nj_screen_.yad, _nj_screen_.cx, _nj_screen_.cy, (Float *)p, count,
                                 (Float *)_nj_vertex_buf_);
    Uint32 *in = (Uint32 *)_nj_vertex_buf_;
    Uint32 cy = *(Uint32 *)&_nj_screen_.cy;
    Uint32 *blk;
    Sint32 i;

    if (ret < 0)
        return;
    if (ret != 0) {
        nj_vtx_write = njTextureClip3DP((Float *)_nj_vertex_buf_, count, nj_vtx_write);
        return;
    }
    blk = nj_vtx_write;
    for (i = 0; i < count; i++, in += 6, blk += 8) {
        SQ_PTR(blk)[0] = (i == count - 1) ? 0xF0000000 : 0xE0000000;
        SQ_PTR(blk)[1] = in[5];
        SQ_PTR(blk)[2] = in[4];
        SQ_PTR(blk)[3] = in[3];
        SQ_PTR(blk)[4] = in[2];
        SQ_PTR(blk)[5] = in[1];
        SQ_PTR(blk)[6] = in[0];
        SQ_PTR(blk)[7] = cy;
        SQ_SEND(blk);
    }
    nj_vtx_write = blk;
}

/* 8C0575AC: the textured 3D run ends (njEndVertex at the next block) */
void njDrawTexture3DExEnd(void)
{
    njEndVertex((Uint32)nj_vtx_write);
}

/* nj_draw2d.c: Ninja's 2D textured and plain polygons: the start of a run of vertices (the PVR parameter set,
   a buffer's header), the vertices written to the store queues, and the end (the buffer's end) */
#include "sdk.h"
#include "nj_draw2d.h"

/* 8C056C44: starts a run of textured 2D vertices: opaque (trans 0) or translucent; the first vertex block follows
   the buffer's header */
void njDrawTexture2DExStart(Int trans)
{
    if (trans == 0) {
        njSetkmColorMode(0x8000A);
        nj_vtx_write = njStartVertexTexOpaque();
    } else {
        njSetkmColorMode(0x210000A);
        nj_vtx_write = njStartVertexTexTrans();
    }
}

/* 8C056C72: ends the run: the buffer's end is where the next vertex would go */
void njDrawTexture2DExEnd(void)
{
    njEndVertex((Uint32)nj_vtx_write);
}

/* 8C056C98: count textured vertices (6 words each: x, y, z, u, v, colour) as 32-byte PVR vertex blocks: word 0 the
   header (0xE0000000, 0xF0000000 for the last), 1 to 6 the vertex's words, 7 the offset colour, which is the
   caller's fr7 (this routine never sets it; 0 here). count is at least 2: the game's loop runs count - 1 times and
   then the last vertex. */
#ifndef __MWERKS__
/* the port's (host/ta.c; main.c's ika_easy_direct): the vertices handed to the TA's decoder as they are, where it
   takes them, not block by block through the queue */
extern int ika_easy_direct __attribute__((weak));
extern int ika_ta_packed_ok(void) __attribute__((weak));
extern void ika_ta_packed_strip(const Uint32 *v, int count) __attribute__((weak));
#endif
void njDrawTexture2DExSetData(NJS_TEXTURE_VTX *p, Int count)
{
    Uint32 *in = (Uint32 *)p;
    Uint32 *blk = nj_vtx_write;
    Sint32 i;

#ifndef __MWERKS__
    if (&ika_easy_direct != 0 && ika_easy_direct && &ika_ta_packed_ok != 0 && count >= 2 &&
        ((Uint32)blk & 0xFC000000u) != 0xE0000000u && ika_ta_packed_ok()) {
        ika_ta_packed_strip(in, count);
        nj_vtx_write = blk + 8 * count;
        return;
    }
#endif
    for (i = 0; i < count; i++, in += 6, blk += 8) {
        SQ_PTR(blk)[0] = (i == count - 1) ? 0xF0000000 : 0xE0000000;
        SQ_PTR(blk)[1] = in[0];
        SQ_PTR(blk)[2] = in[1];
        SQ_PTR(blk)[3] = in[2];
        SQ_PTR(blk)[4] = in[3];
        SQ_PTR(blk)[5] = in[4];
        SQ_PTR(blk)[6] = in[5];
        SQ_PTR(blk)[7] = 0;
        SQ_SEND(blk);
    }
    nj_vtx_write = blk;
}

/* 8C0563AC: starts a run of plain 2D vertices: opaque (trans 0) or translucent */
void njDrawPolygon2DExStart(Int trans)
{
    if (trans == 0) {
        njSetkmColorMode(0x80002);
        nj_vtx_write = njStartVertexNonTexOpaque();
    } else {
        njSetkmColorMode(0x2100002);
        nj_vtx_write = njStartVertexNonTexTrans();
    }
}

/* 8C0563DA: ends the run */
void njDrawPolygon2DExEnd(void)
{
    njEndVertex((Uint32)nj_vtx_write);
}

/* 8C056400: count plain vertices (4 words each: x, y, z, colour) as 32-byte blocks: word 0 the header, 1 to 3 x, y,
   z, 6 the colour, 7 0xF0000000 (the game's constant); words 4 and 5 (unused by a plain vertex) are left as they
   are. count is at least 2 (as for the textured ones). */
void njDrawPolygon2DExSetData(NJS_POLYGON_VTX *p, Int count)
{
    Uint32 *in = (Uint32 *)p;
    Uint32 *blk = nj_vtx_write;
    Sint32 i;

    for (i = 0; i < count; i++, in += 4, blk += 8) {
        SQ_PTR(blk)[0] = (i == count - 1) ? 0xF0000000 : 0xE0000000;
        SQ_PTR(blk)[1] = in[0];
        SQ_PTR(blk)[2] = in[1];
        SQ_PTR(blk)[3] = in[2];
        SQ_PTR(blk)[6] = in[3];
        SQ_PTR(blk)[7] = 0xF0000000;
        SQ_SEND(blk);
    }
    nj_vtx_write = blk;
}

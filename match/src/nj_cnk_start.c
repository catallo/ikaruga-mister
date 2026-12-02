/* nj_cnk_start.c: the chunk models' PVR parameters: the texture of a tiny chunk and the blend of a blend chunk (words of the
   parameter block nj_param: 0 the control word, 1 the ISP word, 2 the TSP word, 3 the texture word), and the start of a
   run of chunk vertices: the parameter block as a PVR header in the store queue (a 32-byte block, or two when the
   intensity's offset colour is used), the colours that follow it for an intensity run. njStartVertex and
   njStartVertexIntensity pick the routine by the mode, from a table of the control word's bits and the routine. */
#include "sdk.h"
#include "nj_draw2d.h"

/* 8C11EBA0: the blend a chunk model takes in place of its blend chunks' (when the mode flag bit 15 is set) */
Uint32 nj_cnk_blend_override;

/* 8C0587F4: njSetkmCnkTextureNum(tiny, id): the texture id's descriptor from the current texture list sets the TSP word's
   low 6 bits and the texture word; the tiny chunk's bits give the mipmap (bits 12-15 of tiny to 15-18), the filter
   (8-11) and the flip and clamp (id bits 13 to 15). Returns the texture's format word's high half (its type). */
Uint32 njSetkmCnkTextureNum(Uint32 tiny, Uint32 id)
{
    Uint32 *tex = *(Uint32 **)(*(Sint32 *)(nj_param[10]) + (id & 0x1FFF) * 12 + 8);

    nj_param[2] = (nj_param[2] & 0xFFFFFFC0) | (tex[0] & 0x3F);
    nj_param[3] = tex[1];
    nj_param[2] = (nj_param[2] & 0xFFF800FF) | ((tiny & 0xF000) << 3) | (tiny & 0xF00) | ((id & 0x2000) >> 1) |
                  ((id & 0xC000) >> 1);
    return *(Uint32 *)(tex[3] + 4) >> 16;
}

/* 8C05885C: njSetkmCnkBlendMode(head): the TSP word's bits 24-31 take the blend (the head's bits 8-13 to 26-31, and 14-15
   to 24-25); with the flag (nj_flags bit 15) the override's in place of the head's */
void njSetkmCnkBlendMode(Uint32 head)
{
    Uint32 w = nj_param[2] & 0xFFFFFF;

    if (nj_flags & 0x8000)
        head = nj_cnk_blend_override;
    nj_param[2] = w | ((head & 0x3F00) << 18) | ((head & 0xC000) << 10);
}

/* 8C0588E4: starts an opaque run: the parameter block as a header (the TSP word with bit 29 set and the bits the PVR keeps
   cleared), in the opaque buffer; its end is that buffer's record. Returns the next block. The control word's bit 7 is set
   when the mode flags 0x1400 say so. */
Uint32 *njStartVertexOpaque(void)
{
    Uint32 *rec = nj_buf;
    Uint32 a;
    volatile Uint32 *x;

    if (nj_flags & 0x1400)
        nj_param[0] |= 0x80;
    a = rec[0];
    x = (volatile Uint32 *)SQ_PTR(a);
    x[3] = nj_param[3];
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C05892C: as njStartVertexOpaque, to the translucent buffer (the record's word 2): the TSP word with bit 20 set; bit 7
   of the control word when the flags have 0x400 */
Uint32 *njStartVertexTrans(void)
{
    Uint32 *rec = nj_buf + 2;
    Uint32 a;
    volatile Uint32 *x;

    if (nj_flags & 0x400)
        nj_param[0] |= 0x80;
    a = rec[0];
    x = (volatile Uint32 *)SQ_PTR(a);
    x[3] = nj_param[3];
    x[2] = nj_param[2] | 0x100000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C05899C: an opaque intensity run: the header block (words 0 to 3) and the colour c (4 words) as its words 4 to 7 */
Uint32 *njStartVertexIntensityOpaque(Uint32 *c)
{
    Uint32 *rec = nj_buf;
    Uint32 a;
    volatile Uint32 *x;

    if (nj_flags & 0x1400)
        nj_param[0] |= 0x80;
    a = rec[0];
    x = (volatile Uint32 *)SQ_PTR(a);
    x[7] = c[3];
    x[6] = c[2];
    x[5] = c[1];
    x[4] = c[0];
    x[3] = nj_param[3];
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C058A24: as the opaque intensity run with the offset colour o too: the header (words 0 to 3, 4 to 7 left), then a
   block of the colour c (words 0 to 3) and the offset colour o (4 to 7) */
Uint32 *njStartVertexIntensityOpaqueSpec(Uint32 *c, Uint32 *o)
{
    Uint32 *rec = nj_buf;
    Uint32 a;
    volatile Uint32 *x;

    if (nj_flags & 0x1400)
        nj_param[0] |= 0x80;
    a = rec[0];
    x = (volatile Uint32 *)SQ_PTR(a);
    x[3] = nj_param[3];
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    x = (volatile Uint32 *)SQ_PTR(a + 32);
    x[7] = o[3];
    x[6] = o[2];
    x[5] = o[1];
    x[4] = o[0];
    x[3] = c[3];
    x[2] = c[2];
    x[1] = c[1];
    x[0] = c[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 64);
}

/* 8C058AA4: a translucent intensity run (the translucent buffer, the TSP word's bit 20): as the opaque one */
Uint32 *njStartVertexIntensityTrans(Uint32 *c)
{
    Uint32 *rec = nj_buf + 2;
    Uint32 a;
    volatile Uint32 *x;

    if (nj_flags & 0x400)
        nj_param[0] |= 0x80;
    a = rec[0];
    x = (volatile Uint32 *)SQ_PTR(a);
    x[7] = c[3];
    x[6] = c[2];
    x[5] = c[1];
    x[4] = c[0];
    x[3] = nj_param[3];
    x[2] = nj_param[2] | 0x100000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C058B02: a translucent intensity run with the offset colour */
Uint32 *njStartVertexIntensityTransSpec(Uint32 *c, Uint32 *o)
{
    Uint32 *rec = nj_buf + 2;
    Uint32 a;
    volatile Uint32 *x;

    if (nj_flags & 0x400)
        nj_param[0] |= 0x80;
    a = rec[0];
    x = (volatile Uint32 *)SQ_PTR(a);
    x[3] = nj_param[3];
    x[2] = nj_param[2] | 0x100000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    x = (volatile Uint32 *)SQ_PTR(a + 32);
    x[7] = o[3];
    x[6] = o[2];
    x[5] = o[1];
    x[4] = o[0];
    x[3] = c[3];
    x[2] = c[2];
    x[1] = c[1];
    x[0] = c[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 64);
}

/* 8C0DA4A8: by mode (0 to 63): the control word's bits njStartVertex and njStartVertexIntensity take (mode bit 3 the
   translucent buffer; 16 to 31 and 48 to 63 the intensity's) and the routine that starts the run */
typedef Uint32 *(*NjStartFn)();
typedef struct {
    Uint32 bits;
    NjStartFn start;
} NjStartEntry;

NjStartEntry nj_start_tab[64] = {
    { 0x6, (NjStartFn)njStartVertexOpaque }, { 0xE, (NjStartFn)njStartVertexOpaque },
    { 0x2, (NjStartFn)njStartVertexOpaque }, { 0xA, (NjStartFn)njStartVertexOpaque },
    { 0x16, (NjStartFn)njStartVertexOpaque }, { 0x1E, (NjStartFn)njStartVertexOpaque },
    { 0x12, (NjStartFn)njStartVertexOpaque }, { 0x1A, (NjStartFn)njStartVertexOpaque },
    { 0x2000006, (NjStartFn)njStartVertexTrans }, { 0x200000E, (NjStartFn)njStartVertexTrans },
    { 0x2000002, (NjStartFn)njStartVertexTrans }, { 0x200000A, (NjStartFn)njStartVertexTrans },
    { 0x2000016, (NjStartFn)njStartVertexTrans }, { 0x200001E, (NjStartFn)njStartVertexTrans },
    { 0x2000012, (NjStartFn)njStartVertexTrans }, { 0x200001A, (NjStartFn)njStartVertexTrans },
    { 0x26, (NjStartFn)njStartVertexIntensityOpaque }, { 0x2E, (NjStartFn)njStartVertexIntensityOpaqueSpec },
    { 0x22, (NjStartFn)njStartVertexIntensityOpaque }, { 0x2A, (NjStartFn)njStartVertexIntensityOpaque },
    { 0x36, (NjStartFn)njStartVertexIntensityOpaque }, { 0x3E, (NjStartFn)njStartVertexIntensityOpaqueSpec },
    { 0x32, (NjStartFn)njStartVertexIntensityOpaque }, { 0x3A, (NjStartFn)njStartVertexIntensityOpaque },
    { 0x2000026, (NjStartFn)njStartVertexIntensityTrans }, { 0x200002E, (NjStartFn)njStartVertexIntensityTransSpec },
    { 0x2000022, (NjStartFn)njStartVertexIntensityTrans }, { 0x200002A, (NjStartFn)njStartVertexIntensityTrans },
    { 0x2000036, (NjStartFn)njStartVertexIntensityTrans }, { 0x200003E, (NjStartFn)njStartVertexIntensityTransSpec },
    { 0x2000032, (NjStartFn)njStartVertexIntensityTrans }, { 0x200003A, (NjStartFn)njStartVertexIntensityTrans },
    { 0x4, (NjStartFn)njStartVertexOpaque }, { 0xC, (NjStartFn)njStartVertexOpaque },
    { 0x0, (NjStartFn)njStartVertexOpaque }, { 0x8, (NjStartFn)njStartVertexOpaque },
    { 0x14, (NjStartFn)njStartVertexOpaque }, { 0x1C, (NjStartFn)njStartVertexOpaque },
    { 0x10, (NjStartFn)njStartVertexOpaque }, { 0x18, (NjStartFn)njStartVertexOpaque },
    { 0x2000004, (NjStartFn)njStartVertexTrans }, { 0x200000C, (NjStartFn)njStartVertexTrans },
    { 0x2000000, (NjStartFn)njStartVertexTrans }, { 0x2000008, (NjStartFn)njStartVertexTrans },
    { 0x2000014, (NjStartFn)njStartVertexTrans }, { 0x200001C, (NjStartFn)njStartVertexTrans },
    { 0x2000010, (NjStartFn)njStartVertexTrans }, { 0x2000018, (NjStartFn)njStartVertexTrans },
    { 0x24, (NjStartFn)njStartVertexIntensityOpaque }, { 0x2C, (NjStartFn)njStartVertexIntensityOpaqueSpec },
    { 0x20, (NjStartFn)njStartVertexIntensityOpaque }, { 0x28, (NjStartFn)njStartVertexIntensityOpaque },
    { 0x34, (NjStartFn)njStartVertexIntensityOpaque }, { 0x3C, (NjStartFn)njStartVertexIntensityOpaqueSpec },
    { 0x30, (NjStartFn)njStartVertexIntensityOpaque }, { 0x38, (NjStartFn)njStartVertexIntensityOpaque },
    { 0x2000024, (NjStartFn)njStartVertexIntensityTrans }, { 0x200002C, (NjStartFn)njStartVertexIntensityTransSpec },
    { 0x2000020, (NjStartFn)njStartVertexIntensityTrans }, { 0x2000028, (NjStartFn)njStartVertexIntensityTrans },
    { 0x2000034, (NjStartFn)njStartVertexIntensityTrans }, { 0x200003C, (NjStartFn)njStartVertexIntensityTransSpec },
    { 0x2000030, (NjStartFn)njStartVertexIntensityTrans }, { 0x2000038, (NjStartFn)njStartVertexIntensityTrans },
};

/* 8C058972: njStartVertex(mode): the control word's bits 0-7 and 24-27 are replaced by the mode's, then the mode's
   routine starts the run (with 0: no colour). Returns the next block. */
Uint32 *njStartVertex(Int mode)
{
    nj_param[0] = (nj_param[0] & 0xF0FFFF00) | nj_start_tab[mode].bits;
    return nj_start_tab[mode].start(0);
}

/* 8C058BA0: njStartVertexIntensity(mode, c, o): as njStartVertex, with the colour c (and the offset colour o, for the
   modes that have one) */
Uint32 *njStartVertexIntensity(Int mode, Uint32 *c, Uint32 *o)
{
    nj_param[0] = (nj_param[0] & 0xF0FFFF00) | nj_start_tab[mode].bits;
    return nj_start_tab[mode].start(c, o);
}

/* The SDK's intensity starts (njkm_.obj): the colour c (four floats: the diffuse) in the header block's words 4 to 7, and
   the offset colour s in the H forms (the second block's words 4 to 7, the colour c its words 0 to 3). The textured
   header's word 3 is the texture word; the non-textured one has none. Every start sends its block(s) through the store
   queue and sets the buffer record's end; the opaque ones use buffer 0 and the translucent ones buffer 2 (nj_buf + 2). */

/* 8C058300: a plain opaque run with the colour c: the header (word 2 masked, as the opaque start's) and c */
Uint32 *njStartVertexNonTexOpaqueIntens(Float *c)
{
    Uint32 *rec = nj_buf;
    Uint32 a = rec[0];
    volatile Uint32 *x = SQ_PTR(a);
    Uint32 *cw = (Uint32 *)c;

    x[7] = cw[3];
    x[6] = cw[2];
    x[5] = cw[1];
    x[4] = cw[0];
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C05834C: the same for a plain translucent run (buffer 2; the header's word 2 unmasked) */
Uint32 *njStartVertexNonTexTransIntens(Float *c)
{
    Uint32 *rec = nj_buf + 2;
    Uint32 a = rec[0];
    volatile Uint32 *x = SQ_PTR(a);
    Uint32 *cw = (Uint32 *)c;

    x[7] = cw[3];
    x[6] = cw[2];
    x[5] = cw[1];
    x[4] = cw[0];
    x[2] = nj_param[2];
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C058392: a textured opaque run with the colour c: the header (word 3 the texture word, word 2 masked) and c */
Uint32 *njStartVertexTexOpaqueIntens(Float *c)
{
    Uint32 *rec = nj_buf;
    Uint32 a = rec[0];
    volatile Uint32 *x = SQ_PTR(a);
    Uint32 *cw = (Uint32 *)c;

    x[7] = cw[3];
    x[6] = cw[2];
    x[5] = cw[1];
    x[4] = cw[0];
    x[3] = nj_param[3];
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C058404: a textured translucent run with the colour c (buffer 2; word 2 unmasked) */
Uint32 *njStartVertexTexTransIntens(Float *c)
{
    Uint32 *rec = nj_buf + 2;
    Uint32 a = rec[0];
    volatile Uint32 *x = SQ_PTR(a);
    Uint32 *cw = (Uint32 *)c;

    x[7] = cw[3];
    x[6] = cw[2];
    x[5] = cw[1];
    x[4] = cw[0];
    x[3] = nj_param[3];
    x[2] = nj_param[2];
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return (Uint32 *)(a + 32);
}

/* 8C05844E: a textured opaque run with the colour c and the specular s: the header block (words 0 to 3; 4 to 7 not written),
   then a second block of c (words 0 to 3) and s (words 4 to 7) at a + 32; returns the block after the second */
Uint32 *njStartVertexTexOpaqueIntensH(Float *c, Float *s)
{
    Uint32 *rec = nj_buf;
    Uint32 a = rec[0];
    volatile Uint32 *x = SQ_PTR(a);
    volatile Uint32 *y;
    Uint32 *cw = (Uint32 *)c;
    Uint32 *sw = (Uint32 *)s;

    x[3] = nj_param[3];
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    y = SQ_PTR(a + 32);
    y[7] = sw[3];
    y[6] = sw[2];
    y[5] = sw[1];
    y[4] = sw[0];
    y[3] = cw[3];
    y[2] = cw[2];
    y[1] = cw[1];
    y[0] = cw[0];
    SQ_SEND(y);
    nj_end = rec;
    return (Uint32 *)(a + 64);
}

/* 8C0584BC: the translucent form of njStartVertexTexOpaqueIntensH (buffer 2; the header's word 2 unmasked) */
Uint32 *njStartVertexTexTransIntensH(Float *c, Float *s)
{
    Uint32 *rec = nj_buf + 2;
    Uint32 a = rec[0];
    volatile Uint32 *x = SQ_PTR(a);
    volatile Uint32 *y;
    Uint32 *cw = (Uint32 *)c;
    Uint32 *sw = (Uint32 *)s;

    x[3] = nj_param[3];
    x[2] = nj_param[2];
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    y = SQ_PTR(a + 32);
    y[7] = sw[3];
    y[6] = sw[2];
    y[5] = sw[1];
    y[4] = sw[0];
    y[3] = cw[3];
    y[2] = cw[2];
    y[1] = cw[1];
    y[0] = cw[0];
    SQ_SEND(y);
    nj_end = rec;
    return (Uint32 *)(a + 64);
}

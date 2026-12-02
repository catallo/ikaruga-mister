/* nj_state.c: Ninja's draw state: the PVR parameter block (njSetkmColorMode, the texture filter, the colour
   blending, the background colour) and the vertex buffers' headers (njStartVertex*, njEndVertex) that the 2D draw
   routines start and end with. Store-queue blocks are written word by word, then sent (SQ_SEND). */
#include "sdk.h"
#include "nj_draw2d.h"

/* Kamui's background routines (the km* layer stays calls) */
void kmSetBackGroundRenderState(Uint32 *rs);
void kmSetBackGroundPlane(Uint32 **planes, Sint32 a, Sint32 b);

/* 8C0D7830: the blend factor's code by mode, for njColorBlendingMode (entries 0 to 11; the game reads 12 of them) */
Uint32 nj_blend_tab[12] = {
    0xFF, 0xFF, 6, 2, 7, 3, 5, 3, 4, 2, 1, 0,
};

/* 8C0553EE: the texture filter bits (13, 14) of the blend word: the mode's bits go in (the others are cleared) */
void njTextureFilterMode(Int mode)
{
    nj_param[2] = (nj_param[2] & 0xFFFF9FFF) | mode;
}

/* 8C05545E: the blending factor of the source (target 0, bits 29-31) or the destination (else, bits 26-28) of the
   blend word, from nj_blend_tab; mode 0 replaces bits 26-31 by 0xB0000000's (101100 in those bits) */
void njColorBlendingMode(Int target, Int mode)
{
    if (mode == 0) {
        nj_param[2] = (nj_param[2] & 0x03FFFFFF) | 0xB0000000;
    } else if (target == 0) {
        nj_param[2] = (nj_param[2] & 0x1FFFFFFF) | (nj_blend_tab[mode] << 29);
    } else {
        nj_param[2] = (nj_param[2] & 0xE3FFFFFF) | (nj_blend_tab[mode] << 26);
    }
}

/* the background plane's three vertices: (0, 0) at 1e-5 deep, (w, 0) and (0, h), with colours col1, col2, col3.
   The frame is the game's: the plane's list of three pointers, the vertices, the render state the Kamui routine
   reads (its last three words are set here, the rest is the frame's). */
typedef struct NjBackFrame {
    Uint32 *plane[3];               /* the vertices' addresses */
    Uint32 vtx[24];                 /* three 32-byte PVR vertices: word 0 the header, 1 x, 2 y, 3 z, 6 the colour */
    Uint32 rs[36];                  /* the render state (144 bytes: not written here) */
    Uint32 rs_tail[3];              /* the render state's last three words */
    Uint32 pad[4];                  /* the game's frame is 16 bytes bigger: the same size, so the stack under the callee
                                      is the same in both (the Kamui routine's struct is the same bytes) */
} NjBackFrame;

/* 8C055850: the background (the screen's clear plane) in the three colours */
void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    NjBackFrame f;
    Uint32 *v = f.vtx;

    v[0] = 0xE0000000;
    v[1] = 0;
    v[2] = 0;
    v[3] = 0x3727C5AC;              /* 1e-5 */
    v[6] = col1;
    v[8] = 0xE0000000;
    v[9] = *(Uint32 *)&nj_back_w;
    v[10] = 0;
    v[11] = 0x3727C5AC;
    v[14] = col2;
    v[16] = 0xF0000000;             /* the plane's last vertex */
    v[17] = 0;
    v[18] = *(Uint32 *)&nj_back_h;
    v[19] = 0x3727C5AC;
    v[22] = col3;

    f.plane[0] = v;
    f.plane[1] = v + 8;
    f.plane[2] = v + 16;
    f.rs_tail[0] = 0x808C0002;
    f.rs_tail[1] = 0xC0000000;
    f.rs_tail[2] = 0x208004C0;

    kmSetBackGroundRenderState(f.rs);
    kmSetBackGroundPlane(f.plane, 0, 0x20);
}

/* 8C058124: a non-textured opaque buffer's header (the parameter block's words 0 to 2, the last masked), and the
   buffer's address after it; the record's word is set to where njEndVertex will write */
Uint32 *njStartVertexNonTexOpaque(void)
{
    Uint32 *rec = nj_buf;
    volatile Uint32 *x = SQ_PTR(rec[0]);

    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return SQ_AFTER(x, 8);
}

/* 8C058156: the same for a non-textured translucent buffer (the record's word 2, the header unmasked) */
Uint32 *njStartVertexNonTexTrans(void)
{
    Uint32 *rec = nj_buf;
    volatile Uint32 *x = SQ_PTR(rec[2]);

    x[2] = nj_param[2];
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec + 2;
    return SQ_AFTER(x, 8);
}

/* 8C058182: a textured opaque buffer's header: the parameter block's words 0 to 3 (word 2 masked) */
Uint32 *njStartVertexTexOpaque(void)
{
    Uint32 *rec = nj_buf;
    volatile Uint32 *x = SQ_PTR(rec[0]);

    x[3] = nj_param[3];
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec;
    return SQ_AFTER(x, 8);
}

/* 8C0581BA: a textured translucent buffer's header (the record's word 2; words 0 to 3 unmasked) */
Uint32 *njStartVertexTexTrans(void)
{
    Uint32 *rec = nj_buf;
    volatile Uint32 *x = SQ_PTR(rec[2]);

    x[3] = nj_param[3];
    x[2] = nj_param[2];
    x[1] = nj_param[1];
    x[0] = nj_param[0];
    SQ_SEND(x);
    nj_end = rec + 2;
    return SQ_AFTER(x, 8);
}

/* 8C058524: a sprite's buffer, non-textured and opaque: the header as njStartVertexNonTexOpaque's, word 4 the colour
   (njDrawLineExStart's and the sprite draws'); the record's word 0 buffer; returns the first vertex block */
Uint32 *njStartVertexNonTexSpriteOpaque(Uint32 color)
{
    Uint32 *rec = nj_buf;
    volatile Uint32 *x = SQ_PTR(rec[0]);

    x[4] = color;
    x[2] = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    x[1] = nj_param[1];
    if ((nj_flags & 0x400) == 0) {
        x[0] = (nj_param[0] & 0x30000) | 0xA0800000;
    } else {
        x[0] = (nj_param[0] & 0x30000) | 0xA0800080;
    }
    SQ_SEND(x);
    nj_end = rec;
    return SQ_AFTER(x, 8);
}

/* 8C058594: the same for a sprite's translucent buffer (the record's word 2; word 2 with bit 19 cleared and bit 20
   set, the header's colour bits from the flags as the opaque one's) */
Uint32 *njStartVertexNonTexSpriteTrans(Uint32 color)
{
    Uint32 *rec = nj_buf;
    volatile Uint32 *x = SQ_PTR(rec[2]);

    x[4] = color;
    x[2] = (nj_param[2] & 0xFFF7FFFF) | 0x100000;
    x[1] = nj_param[1];
    if ((nj_flags & 0x400) == 0) {
        x[0] = (nj_param[0] & 0x30000) | 0xA2800000;
    } else {
        x[0] = (nj_param[0] & 0x30000) | 0xA2800080;
    }
    SQ_SEND(x);
    nj_end = rec + 2;
    return SQ_AFTER(x, 8);
}

/* 8C05868A: writes p to the record word that the buffer's start set (the buffer's end, for the next start) */
void njEndVertex(Uint32 p)
{
    *nj_end = p;
}

/* 8C0586D4: the PVR colour mode: word 0's bits (the offset and the blend bits from mode), word 2's bit 20 from
   mode, word 6 is mode; the flags decide whether bit 7 is set */
void njSetkmColorMode(Uint32 mode)
{
    Uint32 w;

    if ((nj_flags & 0x400) == 0 && ((nj_flags & 0x1000) == 0 || (mode & 0x2100000) != 0)) {
        w = (nj_param[0] & 0xFDFFFF00) | (mode & 0x200007F);
    } else {
        w = (nj_param[0] & 0xFDFFFF00) | (mode & 0x20000FF) | 0x80;
    }
    nj_param[0] = w;
    nj_param[2] = (nj_param[2] & 0xFFEFFFFF) | (mode & 0x100000);
    nj_param[6] = mode;
}

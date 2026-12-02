/* nj_cnk_tex3d.c: Ninja's 3D textured polygon: njDrawTexture3DEx (n vertices x y z u v colour, through the current
   matrix to the screen, as one strip to the store queue) and njCalcPointT3DP, which transforms them. The vertex buffer
   (_nj_vertex_buf_) holds the screen vertices, 6 words each: colour, v, u, 1/zn, screen y, screen x (the order the
   store-queue block takes them in, reversed). */
#include "sdk.h"
#include "nj_cnk.h"

/* 8C056DE4: njCalcPointT3DP(xad, yad, cx, cy, src, n, dst): n vertices (x y z u v colour) from src through the XMTRX to
   dst's 6-word vertices. zn = -z; the screen x is x * xad / zn + cx and y likewise (cy, yad). Returns -1 when a vertex
   is beyond the far clip (the vertices before it are written), else 1 if one is not past the near clip, else 0. n is
   at least 1. */
Sint32 njCalcPointT3DP(Float xad, Float yad, Float cx, Float cy, Float *src, Int n, Float *dst)
{
    Sint32 ret = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_XF_GET();
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        zn = -v[2];
        ooz = v[3] / zn;
        if (zn > _nj_clip_.f_clip)
            return -1;
        ((Uint32 *)dst)[0] = ((Uint32 *)src)[5];
        ((Uint32 *)dst)[1] = ((Uint32 *)src)[4];
        ((Uint32 *)dst)[2] = ((Uint32 *)src)[3];
        dst[3] = ooz;
        dst[4] = v[1] * yad * ooz + cy;
        dst[5] = v[0] * xad * ooz + cx;
        if (!(zn > _nj_clip_.n_clip))
            ret = 1;
        src += 6;
        dst += 6;
        n--;
    } while (n != 0);
    return ret;
}

/* 8C056D00: njDrawTexture3DEx(p, n, trans): the n vertices (x y z u v colour) of p as one textured strip, opaque (trans
   0) or translucent: the vertices are made screen vertices in the vertex buffer, and then written, by the near clip
   when one is not in front of it (and by the far clip's early end, nothing). Word 7 of a block (the offset colour) is
   the game's fr7: the screen's centre y (_nj_screen_.cy). */
void njDrawTexture3DEx(NJS_TEXTURE_VTX *p, Int n, Int trans)
{
    Sint32 ret = njCalcPointT3DP(_nj_screen_.xad, _nj_screen_.yad, _nj_screen_.cx, _nj_screen_.cy, (Float *)p, n,
                                 (Float *)_nj_vertex_buf_);
    Uint32 *blk;
    Uint32 *in;
    Sint32 i;

    if (ret < 0)
        return;
    if (trans == 0) {
        njSetkmColorMode(0x8000A);
        blk = njStartVertexTexOpaque();
    } else {
        njSetkmColorMode(0x210000A);
        blk = njStartVertexTexTrans();
    }
    if (ret != 0) {
        blk = njTextureClip3DP((Float *)_nj_vertex_buf_, n, blk);
    } else {
        in = (Uint32 *)_nj_vertex_buf_;
        for (i = 0; i < n; i++, in += 6, blk += 8) {
            SQ_PTR(blk)[0] = (i == n - 1) ? 0xF0000000 : 0xE0000000;
            SQ_PTR(blk)[1] = in[5];
            SQ_PTR(blk)[2] = in[4];
            SQ_PTR(blk)[3] = in[3];
            SQ_PTR(blk)[4] = in[2];
            SQ_PTR(blk)[5] = in[1];
            SQ_PTR(blk)[6] = in[0];
            SQ_PTR(blk)[7] = *(Uint32 *)&_nj_screen_.cy;
            SQ_SEND(blk);
        }
    }
    njEndVertex((Uint32)blk);
}

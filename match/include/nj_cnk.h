/* nj_cnk.h: what the chunk-model drawing's files share (match/src/nj_cnk_*.c): the SH-4's vector multiply by the
   current matrix (XMTRX) written so that the SH-4 build and the host build give the same bits, the product-sum of the
   game's fmac, and the 3D texture routines'. */
#ifndef NJ_CNK_H
#define NJ_CNK_H

#include "sdk.h"
#include "nj_draw2d.h"

#ifdef __MWERKS__
#include <Sh4_mwerks.h>
/* the XMTRX's 16 floats in a local (the vertex routines dot the light with its columns); the multiply is the real XMTRX's */
#define CNK_XF_DECL Float cnk_xf_[16];
#define CNK_XF_GET() st_ext(cnk_xf_)
/* the dot product of two vectors of four floats, one rounding (fipr): the first the game's FVm, the second its FVn */
#define CNK_FIPR(A, B) fipr((Float *)(A), (Float *)(B))
/* out[0..3] = XMTRX times v[0..3] (v and out are arrays of four floats; may be the same) */
#define CNK_FTRV(V, OUT) ftrv((Float *)(V), (Float *)(OUT))
/* a * b + c, as our compiler makes it (fmul, fadd): the game's fmac does not round the product: the host's does that */
#define CNK_FMAC(A, B, C) ((A) * (B) + (C))
#else
#include <math.h>
#include <sh4_fpu_host.h>
/* the host keeps the XMTRX in nj_matrix.c: njGetMatrix copies it once to a local, which FTRV then multiplies by */
#define CNK_XF_DECL Float cnk_xf_[16];
#define CNK_XF_GET() njGetMatrix((NJS_MATRIX *)cnk_xf_)
/* ika_draw_plain (the port's, host/lib.c; on by default on the MiSTer, IKA_DRAW_EXACT=1 for the SH-4's bits): these
   routines only make the vertices sent to the screen (nothing the game's state reads), so there the vector maths may be
   the host's own: each product exact in double, the sum rounded once, as close to FIPR/FTRV as the last bit, at a
   tenth of the model's cost. The game's other maths (nj_matrix.c, nj_3d_vec.c, nj_camera.c) keeps the model's bits.
   Weak: a build without the port's lib.c (none set) takes the model. */
extern int ika_draw_plain __attribute__((weak));
static inline int cnk_plain(void) { return &ika_draw_plain != 0 && ika_draw_plain; }
static inline void cnk_ftrv_host(const float *xm, const float *v, float *out)
{
    if (cnk_plain()) {
        double a = v[0], b = v[1], c = v[2], d = v[3];
        float o0 = (float)(a * xm[0] + b * xm[4] + c * xm[8] + d * xm[12]);
        float o1 = (float)(a * xm[1] + b * xm[5] + c * xm[9] + d * xm[13]);
        float o2 = (float)(a * xm[2] + b * xm[6] + c * xm[10] + d * xm[14]);
        float o3 = (float)(a * xm[3] + b * xm[7] + c * xm[11] + d * xm[15]);
        out[0] = o0, out[1] = o1, out[2] = o2, out[3] = o3;
        return;
    }
    ika_ftrv(xm, v, out);
}
static inline float cnk_fipr_host(const float *a, const float *b)
{
    if (cnk_plain())
        return (float)((double)a[0] * b[0] + (double)a[1] * b[1] + (double)a[2] * b[2] + (double)a[3] * b[3]);
    return ika_fipr(a, b);
}
#define CNK_FTRV(V, OUT) cnk_ftrv_host(cnk_xf_, (const float *)(V), (float *)(OUT))
#define CNK_FIPR(A, B) cnk_fipr_host((const float *)(A), (const float *)(B))
/* the game's fmac (a product not rounded before the sum): fmaf, which the Cortex-A9 has no instruction for (libm's
   was 5% of a heavy frame, two a vertex); with ika_draw_plain the product in double, exact, and the sum rounded twice */
#define CNK_FMAC(A, B, C) (cnk_plain() ? (Float)((double)(A) * (double)(B) + (double)(C)) : fmaf((A), (B), (C)))
/* ika_draw_cull (the port's, host/lib.c; on by default on the MiSTer, IKA_DRAW_CULL=0 off): the Easy strips' triangles
   that face away are not written (nj_cnk_strip.c). The game's Easy writers write every triangle and leave the hidden
   ones to the depth test, half a closed model's; the Simple writers (nj_cnk_simple_tex.c) leave them out by this same
   test of the same chunks. Only where the hidden ones change nothing: an opaque chunk that is not two-sided
   (cnk_easy_both, the chunk's head as njCnkEasyPlist reads it: its two-sided and use-alpha bits). */
extern int ika_draw_cull __attribute__((weak));
extern int cnk_easy_both;
static inline int cnk_cull(void) { return &ika_draw_cull != 0 && ika_draw_cull && (ika_draw_cull != 2 || !cnk_easy_both); }
/* a two-sided or use-alpha chunk goes through the same writer with every facing kept (only its triangles off the
   screen left out, and its corners handed straight on): a quarter of stage 4's chunks, which went the game's
   block-at-a-time way through the queue */
static inline int cnk_keep_faces(void) { return cnk_easy_both != 0; }
#endif

/* a float's bits and the bits' float: a move, as the SH-4's fmov makes it */
static inline Uint32 cnk_bits(Float f)
{
    union { Float f; Uint32 u; } c;
    c.f = f;
    return c.u;
}

static inline Float cnk_float(Uint32 u)
{
    union { Float f; Uint32 u; } c;
    c.u = u;
    return c.f;
}

/* the Easy single light (nj_light.c's nj_cnk_easy_light, 8C11EFBC): its direction in the world, minus its intensity, its
   ambient */
typedef struct {
    Float x, y, z;
    Float neg_inten;
    Float ambient;
} NJ_CNK_LIGHT_E;
extern NJ_CNK_LIGHT_E nj_cnk_easy_light;

/* the vertex list being drawn (8C11EFD0, right after the Easy light: the vertex routines get the light's address and
   read this through it): how many vertices (the chunk's count), the chunk's vertices, and the screen-vertex buffer they
   go to: its address, and the store-queue address of the same (the buffer is main RAM, written through the store queue) */
typedef struct {
    Sint32 count;
    Float *src;
    Float *dst_c;                   /* the game invalidates the cache lines of this */
    Float *dst;
} NJ_CNK_VLIST;
extern NJ_CNK_VLIST nj_cnk_vlist;

/* the polygon list and the model draw (nj_cnk_plist.c) */
void njCnkEasyPlist(Sint16 *p, Sint32 vtype, Sint32 near, Float *vbuf);
Sint32 njCnkEasyDrawModel(NJS_CNK_MODEL *model);
Sint32 njCnkModelClip(NJS_CNK_MODEL *model);

/* the strips (nj_cnk_strip.c): the polygon and texture strip writers, not clipped */
Uint32 *njCnkEasyPolygon(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkEasyTexture(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* the vertex routines (nj_cnk_vertex.c): each takes the Easy light, and the VNNF one the chunk's head too */
Sint32 njCnkEasyVertexV(NJ_CNK_LIGHT_E *light);
Sint32 njCnkEasyVertexV1(NJ_CNK_LIGHT_E *light);
Sint32 njCnkEasyVertexVD8(NJ_CNK_LIGHT_E *light);
Sint32 njCnkEasyVertexVN(NJ_CNK_LIGHT_E *light);
Sint32 njCnkEasyVertexVN1(NJ_CNK_LIGHT_E *light);
Sint32 njCnkEasyVertexVND8(NJ_CNK_LIGHT_E *light);
Sint32 njCnkEasyVertexVNNF(NJ_CNK_LIGHT_E *light, Sint32 head);

/* the vertex totals of the model being drawn (nj_cnk_vlist.c) and the list walker */
extern Sint32 nj_cnk_near;                  /* 8C130C40 */
extern Sint32 nj_cnk_total;                 /* 8C130C44 */
Uint32 njSqAddress(Uint32 addr);
Uint32 njCnkEasyVlist(Sint16 *list, Float *vbuf);

/* the screen vertex buffer's entry (NJS_CNK_EASY_BUF, 16 bytes) at store-queue address A: four words, written to the
   block (32 bytes, aligned) that holds A; CNK_FLUSH sends that block (the game's pref) */
#define CNK_SQ_BLOCK(A) SQ_PTR((Uint32)(A) & ~31u)
#define CNK_PUT4(A, W0, W1, W2, W3) { \
    volatile Uint32 *q_ = (volatile Uint32 *)CNK_SQ_BLOCK(A) + (((Uint32)(A) & 31) >> 2); \
    q_[0] = (W0); q_[1] = (W1); q_[2] = (W2); q_[3] = (W3); \
}
#define CNK_FLUSH(A) SQ_SEND(CNK_SQ_BLOCK(A))

/* 8C056DE4 */
Sint32 njCalcPointT3DP(Float xad, Float yad, Float cx, Float cy, Float *src, Int n, Float *dst);
/* 8C056E50, 8C056FF0: the polygons' clipping (the vertices in the buffer: 6 words each), to the store queue at out */
Uint32 *njTextureClip3DP(Float *buf, Int n, Uint32 *out);
Uint32 *njTextureNearClip3DP(Float *a, Float *b, Float *c, Uint32 *out);

#endif

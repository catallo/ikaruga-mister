/* nj_cnk_simple_penv.c: the Simple chunk model's environment-mapped polygon strips (the siblings of nj_cnk_simple_poly.c's polygon routines, with
   u and v from the normal in the vertex's seventh and eighth words: 0.5 * normal + the uv scroll + 0.5; the scroll is
   used only when nj_flags bit 17 is set: the plain-named routines test that and otherwise jump to the underscore ones,
   which use 0.5). The variants:
     D8   the colour word (fifth word of the entry) and the specular word go to the block as they are; the others write
          the intensity plus the ambient (at least the ambient) and the specular;
     Db   both faces drawn: the back-facing triangles are strips of their own, lit the other way round (the ambient minus
          the intensity, at least the ambient, and the specular negated); D8Db does not look at the facing at all;
     Clip the near clip: a triangle with a vertex not in front is not written as it is: it closes the open strip and, when
          some vertex is in front, is cut by the Texture...NearClip routine (nj_cnk_simple_te*.c) that goes with the variant.
   The triangles are walked as in nj_cnk_simple_poly.c (the winding: nj_flags bit 31, the count's sign, alternating).
   A block: word 0 header, 1 to 3 the entry's x, y, 1/zn, 4 u, 5 v, 6 and 7 as above.
   The routines are one walker with the variant's options; the game has each as its own code. */
#include "sdk.h"
#include "nj_cnk_simple.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* the near clip's routines (nj_cnk_simple_te*.c; names_sdk.tsv names them): the polygon block is cut with the ambient, the
   triangle's winding sign and the three vertices */
Uint32 *njCnkSimpleTextureD8EnvNearClip(Float sign, Float *a, Float *b, Float *c, Uint32 *out);
Uint32 *njCnkSimpleTextureD8EnvDbNearClip(Float *a, Float *b, Float *c, Uint32 *out);
Uint32 *njCnkSimpleTextureEnvNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out);
Uint32 *njCnkSimpleTextureEnvDbNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out);

#define PE_D8   1                           /* the colour word as it is */
#define PE_CULL 2                           /* only the facing triangles */
#define PE_TWO  4                           /* the back-facing ones too, lit the other way */
#define PE_CLIP 8                           /* the near clip */
#define PE_LT1  16                          /* the clip's test: 1.0 > zn (else: not zn > 1.0) */
#define PE_NC(K) ((K) << 8)                 /* which NearClip: 1 D8Env, 2 D8EnvDb, 3 Env, 4 EnvDb */
#define PE_LAST1 32                         /* the clip call's test of the third vertex: not (1.0 > zn) (else: zn > 1.0) */

#define PE_FRONT 0
#define PE_BACK  1

/* one block at O for the entry E under the header H in the facing's style (PE_FRONT or PE_BACK); O moves on */
#define PE_PUT(O, E, H, CFG, FACE, AMB, U0, V0) { \
    volatile Uint32 *x_ = SQ_PTR(O); \
    volatile Float *xf_ = (volatile Float *)x_; \
    Float w_; \
    x_[0] = (H); \
    x_[1] = ((Uint32 *)(E))[1]; \
    x_[2] = ((Uint32 *)(E))[2]; \
    x_[3] = ((Uint32 *)(E))[3]; \
    xf_[4] = CNK_FMAC(0.5f, (E)[6], (U0)); \
    xf_[5] = CNK_FMAC(0.5f, (E)[7], (V0)); \
    if ((CFG) & PE_D8) { \
        x_[6] = ((Uint32 *)(E))[4]; \
        x_[7] = ((Uint32 *)(E))[5]; \
    } else { \
        if ((FACE) == PE_FRONT) { \
            w_ = (E)[4] + (AMB); \
            xf_[7] = (E)[5]; \
        } else { \
            w_ = (AMB) - (E)[4]; \
            xf_[7] = -(E)[5]; \
        } \
        if ((AMB) > w_) \
            w_ = (AMB); \
        xf_[6] = w_; \
    } \
    SQ_SEND(x_); \
    (O) += 32; \
}

/* the variant's near clip routine on the triangle A, B, C at O; O moves on */
#define PE_NEAR(CFG, AMB, SIGN, A, B, C, O) { \
    switch (((CFG) >> 8) & 15) { \
    case 1: \
        (O) = (Uint32)njCnkSimpleTextureD8EnvNearClip((SIGN), (A), (B), (C), (Uint32 *)(O)); \
        break; \
    case 2: \
        (O) = (Uint32)njCnkSimpleTextureD8EnvDbNearClip((A), (B), (C), (Uint32 *)(O)); \
        break; \
    case 3: \
        (O) = (Uint32)njCnkSimpleTextureEnvNearClip((AMB), (SIGN), (A), (B), (C), (Uint32 *)(O)); \
        break; \
    default: \
        (O) = (Uint32)njCnkSimpleTextureEnvDbNearClip((AMB), (SIGN), (A), (B), (C), (Uint32 *)(O)); \
    } \
}

/* the strips (flags & 0x3FFF of them) of an environment polygon chunk with the variant cfg; u0 and v0: the uv's offsets.
   Each triangle (vertices v0p, v1p, v2p) is facing one way (the front, or the back when PE_TWO), or none (culled, or
   clipped): a strip is open for each face; a triangle closes the strips of the other faces with its second vertex
   (header 0xF0000000) and writes its first vertex (if its face's strip is not begun) and its second. The step after a
   strip's last triangle is a triangle facing none: it closes what is open with the strip's last vertex. */
#define PE_STRIPS(CFG, AMB, U0, V0) { \
    Sint32 nstrips = flags & 0x3FFF; \
    Sint32 skip = ((Uint32)flags >> 14) & 3; \
    Uint32 o = (Uint32)out; \
    Sint32 draw = 0, calc = 0; \
    Sint32 n, run[2], face, clip, k, last; \
    Float *v0p, *v1p, *v2p; \
    Float sign, cross; \
 \
    do { \
        n = *p++; \
        v0p = vbuf + (*p++) * 8; \
        sign = 1.0f; \
        if (nj_flags & 0x80000000) \
            sign = -1.0f; \
        if (n < 0) { \
            n = -n; \
            sign = -sign; \
        } \
        v1p = vbuf + (*p++) * 8; \
        calc += n; \
        n -= 2; \
        run[0] = 0; \
        run[1] = 0; \
        last = 0; \
        v2p = v1p; \
        for (;;) { \
            clip = 0; \
            face = -1; \
            if (!last) { \
                v2p = vbuf + (*p++) * 8; \
                if ((CFG) & PE_CLIP) { \
                    if ((CFG) & PE_LT1) \
                        clip = (1.0f > v0p[0] || 1.0f > v1p[0] || 1.0f > v2p[0]); \
                    else \
                        clip = !(v0p[0] > 1.0f && v1p[0] > 1.0f && v2p[0] > 1.0f); \
                } \
                if (!clip) { \
                    face = PE_FRONT; \
                    if ((CFG) & (PE_CULL | PE_TWO)) { \
                        cross = ((v1p[1] - v0p[1]) * (v2p[2] - v1p[2]) - (v1p[2] - v0p[2]) * (v2p[1] - v1p[1])) * sign; \
                        if (!(0.0f > cross)) \
                            face = ((CFG) & PE_TWO) ? PE_BACK : -1; \
                    } \
                } \
            } \
            for (k = 0; k < 2; k++) { \
                if (k != face && run[k] != 0) { \
                    PE_PUT(o, v1p, 0xF0000000, (CFG), k, (AMB), (U0), (V0)) \
                    draw += run[k] + 1; \
                    run[k] = 0; \
                } \
            } \
            if (face >= 0) { \
                if (run[face] == 0) { \
                    PE_PUT(o, v0p, 0xE0000000, (CFG), face, (AMB), (U0), (V0)) \
                    run[face]++; \
                } \
                PE_PUT(o, v1p, 0xE0000000, (CFG), face, (AMB), (U0), (V0)) \
                run[face]++; \
            } \
            if (last) \
                break; \
            if (clip && (v0p[0] > 1.0f || v1p[0] > 1.0f || ((CFG) & PE_LAST1 ? !(1.0f > v2p[0]) : v2p[0] > 1.0f))) \
                PE_NEAR((CFG), (AMB), sign, v0p, v1p, v2p, o) \
            sign = -sign; \
            n--; \
            v0p = v1p; \
            p += skip; \
            v1p = v2p; \
            if (n == 0) \
                last = 1; \
        } \
        nstrips--; \
    } while (nstrips != 0); \
    _nj_draw_polygon_ += draw; \
    _nj_calc_polygon_ += calc; \
    return (Uint32 *)o; \
}

/* the uv offsets of the plain-named routines: the scroll plus 0.5 when nj_flags bit 17 is set, else 0.5 */
#define PE_SCROLL(U, V) { \
    (U) = 0.5f; (V) = 0.5f; \
    if (nj_flags & 0x20000) { (U) = _nj_uv_scroll_u_ + 0.5f; (V) = _nj_uv_scroll_v_ + 0.5f; } \
}

/* 8C04A5A4: njCnkSimplePolygonD8Env(strips, vbuf, flags, out): the facing triangles, colour word as it is */
Uint32 *njCnkSimplePolygonD8Env(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Float u, v;
    PE_SCROLL(u, v);
    PE_STRIPS(PE_D8 | PE_CULL, 0.0f, u, v)
}

/* 8C04A7C4: njCnkSimplePolygonD8EnvClip(strips, vbuf, flags, out): as D8Env with the near clip (a vertex's zn not over 1.0
   is not in front) */
Uint32 *njCnkSimplePolygonD8EnvClip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Float u, v;
    PE_SCROLL(u, v);
    PE_STRIPS(PE_D8 | PE_CULL | PE_CLIP | PE_NC(1), 0.0f, u, v)
}

/* 8C04ABF0: njCnkSimplePolygonD8EnvDbClip(strips, vbuf, flags, out): as D8EnvDb with the near clip */
Uint32 *njCnkSimplePolygonD8EnvDbClip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Float u, v;
    PE_SCROLL(u, v);
    PE_STRIPS(PE_D8 | PE_CLIP | PE_NC(2), 0.0f, u, v)
}

Uint32 *njCnkSimplePolygonEnvNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimplePolygonEnvClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimplePolygonEnvDbNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimplePolygonEnvDbClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* 8C04BBE4: njCnkSimplePolygonEnv(ambient, strips, vbuf, flags, out): the facing triangles with the uv scroll (the
   underscore routine without it, when nj_flags bit 17 is clear) */
Uint32 *njCnkSimplePolygonEnv(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (!(nj_flags & 0x20000))
        return njCnkSimplePolygonEnvNoScroll(ambient, p, vbuf, flags, out);
    PE_STRIPS(PE_CULL, ambient, _nj_uv_scroll_u_ + 0.5f, _nj_uv_scroll_v_ + 0.5f)
}

/* 8C04BE48: njCnkSimplePolygonEnvNoScroll: njCnkSimplePolygonEnv without the scroll */
Uint32 *njCnkSimplePolygonEnvNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    PE_STRIPS(PE_CULL, ambient, 0.5f, 0.5f)
}

/* 8C04C034: njCnkSimplePolygonEnvClip(ambient, strips, vbuf, flags, out): as Env with the near clip */
Uint32 *njCnkSimplePolygonEnvClip(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (!(nj_flags & 0x20000))
        return njCnkSimplePolygonEnvClipNoScroll(ambient, p, vbuf, flags, out);
    PE_STRIPS(PE_CULL | PE_CLIP | PE_NC(3), ambient, _nj_uv_scroll_u_ + 0.5f, _nj_uv_scroll_v_ + 0.5f)
}

/* 8C04C340: njCnkSimplePolygonEnvClipNoScroll: njCnkSimplePolygonEnvClip without the scroll (its clip test is 1.0 > zn) */
Uint32 *njCnkSimplePolygonEnvClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    PE_STRIPS(PE_CULL | PE_CLIP | PE_LT1 | PE_NC(3), ambient, 0.5f, 0.5f)
}

/* 8C04C5AC: njCnkSimplePolygonEnvDb(ambient, strips, vbuf, flags, out): both faces, with the scroll */
Uint32 *njCnkSimplePolygonEnvDb(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (!(nj_flags & 0x20000))
        return njCnkSimplePolygonEnvDbNoScroll(ambient, p, vbuf, flags, out);
    PE_STRIPS(PE_TWO, ambient, _nj_uv_scroll_u_ + 0.5f, _nj_uv_scroll_v_ + 0.5f)
}

/* 8C04C930: njCnkSimplePolygonEnvDbNoScroll: njCnkSimplePolygonEnvDb without the scroll */
Uint32 *njCnkSimplePolygonEnvDbNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    PE_STRIPS(PE_TWO, ambient, 0.5f, 0.5f)
}

/* 8C04CBF4: njCnkSimplePolygonEnvDbClip(ambient, strips, vbuf, flags, out): both faces, near clip (1.0 > zn), scroll */
Uint32 *njCnkSimplePolygonEnvDbClip(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (!(nj_flags & 0x20000))
        return njCnkSimplePolygonEnvDbClipNoScroll(ambient, p, vbuf, flags, out);
    PE_STRIPS(PE_TWO | PE_CLIP | PE_LT1 | PE_NC(4), ambient, _nj_uv_scroll_u_ + 0.5f, _nj_uv_scroll_v_ + 0.5f)
}

/* 8C04D294: njCnkSimplePolygonEnvDbClipNoScroll: njCnkSimplePolygonEnvDbClip without the scroll */
Uint32 *njCnkSimplePolygonEnvDbClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    PE_STRIPS(PE_TWO | PE_CLIP | PE_LT1 | PE_LAST1 | PE_NC(4), ambient, 0.5f, 0.5f)
}

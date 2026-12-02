/* nj_cnk_simple_mlist.c: the Simple multi-light chunk model's polygon list (njCnkSimpleMultiPlist, 8C042D6C) and its vertex
   list walker (njCnkSimpleMultiVlist, 8C043792). The polygon list's chunks: 1 blend, 4 cache, 5 use the cache, 8 to 15 a texture
   (its id in the next word), 16 to 63 a material (its size, then the words: the diffuse and ambient colours of the set), 64 to
   66 strips (0x40 plain or with bit 6 set, 0x41 and 0x42 textured), 0xFF the end; the vertex walker's chunks are those of the
   Simple single-light walker (nj_cnk_simple_list.c): a 16-bit head (its type in the low byte; 0x8000 means it continues the last
   list's totals), its size in words, the index of its first vertex, the vertex count, then the vertices; the list ends at a head
   of 0xFF. An index is 64 bytes into the screen-vertex buffer (two store-queue blocks). The vertex chunk's list record (count,
   source, buffer entry, store-queue address) is a local there; a type 0x29 chunk goes to njCnkSimpleMultiVertexVN, 0x2C to VNNF
   (with the head), 0x2A to VND8, the depth-queue versions when nj_cnk_dq.on is set, and any other type counts all its vertices
   as near. The near and total counts are those of nj_cnk_vlist.c's. */
#include "sdk.h"
#include "nj_cnk_multi.h"
#include "nj_cnk_simple.h"
#include "sprite.h"

extern Int _nj_calc_vertex_;                /* 8C11EB7C: the frame's vertex count */
extern Sint32 nj_cnk_near;                  /* 8C130C40 */
extern Sint32 nj_cnk_total;                 /* 8C130C44 */
extern Sint32 nj_cnk_depth;                 /* 8C130C48 */
extern Sint16 *nj_cnk_cache[256];           /* 8C130C4C */
extern Uint32 nj_mat_b[48];                 /* 8C130B20: the Simple multi-light set (its ambient colour at +0x54) */
extern Uint32 nj_flags;                     /* 8C11EB6C */
extern Uint32 _nj_constant_attr_and_;       /* 8C11EB88 */
extern Uint32 _nj_constant_attr_or_;        /* 8C11EB8C */
extern Uint32 _nj_flat_model_flag_;         /* 8C0DA478 */
Uint32 njSqAddress(Uint32 addr);

void njSetkmCnkBlendMode(Uint32 head);
Uint32 njSetkmCnkTextureNum(Uint32 tiny, Uint32 id);
void njCnkSetMaterial(Uint32 head, Sint16 *p, Float *diffuse, Float *ambient, Float *specular);
Uint32 *njStartVertexNonTexOpaque(void);
Uint32 *njStartVertexNonTexTrans(void);
Uint32 *njStartVertexTexOpaque(void);
Uint32 *njStartVertexTexTrans(void);
void njEndVertex(Uint32 p);

Float nj_cnk_simple_multi_diffuse[4];      /* 8C11EAA0: the material's diffuse colour of the Simple multi-light model (a r g b) */
Float nj_cnk_simple_multi_ambient[4];      /* 8C11EAB0: its ambient colour */

/* the Simple multi strip routines (not yet ported). Each takes its colour factors in fr4 onwards (the textured forms take the
   texture scale first; the environment forms take m0 and the three ambient products only), then the list pointer, the
   screen-vertex buffer, the flags word and the store-queue block the start routine returned. The Clip forms are for a strip
   with vertices behind the near clip. */
Uint32 *njCnkSimpleMultiPolygon(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                                Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiPolygonClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                    Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiPolygonEnv(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiPolygonEnvClip(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags,
                                       Uint32 *out);
Uint32 *njCnkSimpleMultiPolygonDiffEnv(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                       Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiPolygonDiffEnvClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                           Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiTexture(Float scale, Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags,
                                Uint32 *out);
Uint32 *njCnkSimpleMultiTextureClip(Float scale, Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags,
                                    Uint32 *out);
Uint32 *njCnkSimpleMultiTextureEnv(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiTextureEnvClip(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags,
                                       Uint32 *out);
Uint32 *njCnkSimpleMultiTextureDiff(Float scale, Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2,
                                    Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiTextureDiffClip(Float scale, Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2,
                                        Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiTextureDiffEnv(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                       Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleMultiTextureDiffEnvClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                           Float *vbuf, Sint32 flags, Uint32 *out);

/* 8C042D6C: njCnkSimpleMultiPlist(p, near, vbuf): runs the polygon list p of a model with the multi-light set. A blend chunk
   sets the blend mode, a texture chunk the texture; a material chunk sets the diffuse and ambient colours (njCnkSetMaterial,
   with the set's ambient colour and no specular). A cache chunk keeps the rest of the list (it ends there); a use-the-cache
   chunk runs the kept list and goes on. A strip chunk is drawn when not every vertex is behind the near clip (near under
   nj_cnk_total): the colour mode and the first vertex block come from the flag byte (bit 3 translucent, the depth queue
   setting it too; bit 1; bit 5 the flat model), then the strip routine: for type 0x40 without bit 6 the plain form; for 0x40
   with bit 6 and for 0x41 and 0x42 the textured colour mode and the form by nj_flags bit 9 (clear: the diffuse forms, which
   take the four diffuse colour words; set: the forms with the diffuse red only) and by bit 6 (the environment forms). The
   colour factors are the diffuse colour and, unless the flag byte has bit 2 (ignore ambient), the ambient colour's products
   with the set's ambient colour; the textured forms of 0x41 and 0x42 (not the environment ones) take the texture scale first.
   A strip's block goes to njEndVertex when the routine returns one. */
void njCnkSimpleMultiPlist(Sint16 *p, Sint32 near, Float *vbuf)
{
    Sint32 head, type, size, sf, mode;
    Uint32 *out, *ret, colormode;
    Float *amb = (Float *)((Uint8 *)nj_mat_b + 0x54);
    Float m0, m1, m2, m3, o0, o1, o2, scale;

    for (;;) {
        head = *p++;
        if (head == 0xFF)
            return;
        type = head & 0xFF;
        if (type < 8) {
            if (type == 1) {
                njSetkmCnkBlendMode((Uint32)head);
            } else if (type == 4) {
                nj_cnk_cache[(head >> 8) & 0xFF] = p;
                nj_cnk_depth++;
                return;
            } else if (type == 5) {
                njCnkSimpleMultiPlist(nj_cnk_cache[(head >> 8) & 0xFF], near, vbuf);
                nj_cnk_depth--;
            }
        } else if (type < 16) {
            njSetkmCnkTextureNum((Uint32)head, (Uint32)*p++);
        } else if (type < 64) {
            size = *p++;
            njCnkSetMaterial((Uint32)head, p, nj_cnk_simple_multi_diffuse, nj_cnk_simple_multi_ambient, 0);
            p += size;
        } else {
            size = (Uint16)*p++;
            sf = *p++;
            if (near < nj_cnk_total) {
                mode = (Uint16)head;
                if (nj_flags & 0x800)
                    mode = (Uint16)((mode & _nj_constant_attr_and_) | _nj_constant_attr_or_);
                mode = (mode >> 8) & 0xFF;
                if (nj_cnk_dq.on != 0)
                    mode |= 8;
                _nj_flat_model_flag_ = 0;
                ret = 0;
                if (type == 0x40 && (mode & 0x40) == 0) {
                    /* the plain form: its colour mode and vertex block, then the diffuse colour and the ambient products */
                    if ((mode & 8) == 0)
                        colormode = (mode & 0x20) ? 0x80010 : 0x80012;
                    else
                        colormode = (mode & 0x20) ? 0x2100010 : 0x2100012;
                    njSetkmColorMode(colormode);
                    if (mode & 0x20)
                        _nj_flat_model_flag_ = 1;
                    if ((mode & 8) == 0)
                        out = njStartVertexNonTexOpaque();
                    else
                        out = njStartVertexNonTexTrans();
                    m0 = nj_cnk_simple_multi_diffuse[0];
                    m1 = nj_cnk_simple_multi_diffuse[1];
                    m2 = nj_cnk_simple_multi_diffuse[2];
                    m3 = nj_cnk_simple_multi_diffuse[3];
                    if (mode & 4) {
                        o0 = 0.0f;
                        o1 = 0.0f;
                        o2 = 0.0f;
                    } else {
                        o0 = nj_cnk_simple_multi_ambient[1] * amb[0];
                        o1 = nj_cnk_simple_multi_ambient[2] * amb[1];
                        o2 = nj_cnk_simple_multi_ambient[3] * amb[2];
                    }
                    if (near == 0)
                        ret = njCnkSimpleMultiPolygon(m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                    else
                        ret = njCnkSimpleMultiPolygonClip(m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                } else if (type == 0x40 || type == 0x41 || type == 0x42) {
                    /* the textured colour mode and vertex block, then the factors of the forms */
                    if ((mode & 8) == 0) {
                        if (mode & 2)
                            colormode = (mode & 0x20) ? 0x80018 : 0x8001A;
                        else
                            colormode = (mode & 0x20) ? 0x8001C : 0x8001E;
                    } else {
                        if (mode & 2)
                            colormode = (mode & 0x20) ? 0x2100018 : 0x210001A;
                        else
                            colormode = (mode & 0x20) ? 0x210001C : 0x210001E;
                    }
                    njSetkmColorMode(colormode);
                    if (mode & 0x20)
                        _nj_flat_model_flag_ = 1;
                    if ((mode & 8) == 0)
                        out = njStartVertexTexOpaque();
                    else
                        out = njStartVertexTexTrans();
                    scale = (type == 0x41) ? 0.00390625f : 0.0009765625f;
                    m0 = nj_cnk_simple_multi_diffuse[0];
                    m1 = nj_cnk_simple_multi_diffuse[1];
                    m2 = nj_cnk_simple_multi_diffuse[2];
                    m3 = nj_cnk_simple_multi_diffuse[3];
                    if (mode & 4) {
                        o0 = 0.0f;
                        o1 = 0.0f;
                        o2 = 0.0f;
                    } else {
                        o0 = nj_cnk_simple_multi_ambient[1] * amb[0];
                        o1 = nj_cnk_simple_multi_ambient[2] * amb[1];
                        o2 = nj_cnk_simple_multi_ambient[3] * amb[2];
                    }
                    if ((nj_flags & 0x200) == 0) {
                        if ((mode & 0x40) == 0) {
                            if (near == 0)
                                ret = njCnkSimpleMultiTextureDiff(scale, m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                            else
                                ret = njCnkSimpleMultiTextureDiffClip(scale, m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                        } else if (type == 0x40) {
                            if (near == 0)
                                ret = njCnkSimpleMultiPolygonDiffEnv(m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                            else
                                ret = njCnkSimpleMultiPolygonDiffEnvClip(m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                        } else {
                            if (near == 0)
                                ret = njCnkSimpleMultiTextureDiffEnv(m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                            else
                                ret = njCnkSimpleMultiTextureDiffEnvClip(m0, m1, m2, m3, o0, o1, o2, p, vbuf, sf, out);
                        }
                    } else {
                        if ((mode & 0x40) == 0) {
                            if (near == 0)
                                ret = njCnkSimpleMultiTexture(scale, m0, o0, o1, o2, p, vbuf, sf, out);
                            else
                                ret = njCnkSimpleMultiTextureClip(scale, m0, o0, o1, o2, p, vbuf, sf, out);
                        } else if (type == 0x40) {
                            if (near == 0)
                                ret = njCnkSimpleMultiPolygonEnv(m0, o0, o1, o2, p, vbuf, sf, out);
                            else
                                ret = njCnkSimpleMultiPolygonEnvClip(m0, o0, o1, o2, p, vbuf, sf, out);
                        } else {
                            if (near == 0)
                                ret = njCnkSimpleMultiTextureEnv(m0, o0, o1, o2, p, vbuf, sf, out);
                            else
                                ret = njCnkSimpleMultiTextureEnvClip(m0, o0, o1, o2, p, vbuf, sf, out);
                        }
                    }
                }
                if (ret != 0)
                    njEndVertex((Uint32)ret);
            }
            p += size - 1;
        }
    }
}

/* the Simple multi-light vertex routines (not yet ported): the four floats they read (fr4 to fr7; the callers leave them as they
   were, and fr7 only matters when not finite, as nj_cnk_mvertex.c's), the list record, the screen; VNNF takes the head */
Sint32 njCnkSimpleMultiVertexVN(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkSimpleMultiVertexVND8(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkSimpleMultiVertexVNNF(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head, Float *screen);
Sint32 njCnkSimpleMultiVertexVNDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkSimpleMultiVertexVND8DepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkSimpleMultiVertexVNNFDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head,
                                            Float *screen);

/* 8C043792: njCnkSimpleMultiVlist(list, vbuf): the vertex chunks of the list into the buffer at vbuf, 64 bytes an index, by
   the routine of their type (a list record on the stack for each chunk). Returns 0. */
Sint32 njCnkSimpleMultiVlist(Sint16 *list, Float *vbuf)
{
    NJ_CNK_VLIST st;
    Sint32 head, size, index, count, near;
    Float *screen = (Float *)&DAT_8c11eb08;  /* _nj_screen_ */

    for (;;) {
        head = *list++;
        if (head == 0xFF)
            break;
        size = (Uint16)*list++;
        index = *list++;
        count = *list++;
        if ((head & 0x8000) == 0) {
            nj_cnk_near = 0;
            nj_cnk_total = 0;
        }
        st.count = count;
        st.src = (Float *)list;
        head &= 0xFFFF7FFF;
        st.dst_c = (Float *)((Uint8 *)vbuf + index * 64);
        st.dst = (Float *)njSqAddress((Uint32)st.dst_c);
        _nj_calc_vertex_ += count;
        if (nj_cnk_dq.on == 0) {
            if ((head & 0xFF) == 0x29)
                near = njCnkSimpleMultiVertexVN(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else if ((head & 0xFF) == 0x2C)
                near = njCnkSimpleMultiVertexVNNF(0.0f, 0.0f, 0.0f, 0.0f, &st, head, screen);
            else if ((head & 0xFF) == 0x2A)
                near = njCnkSimpleMultiVertexVND8(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else
                near = count;
        } else {
            if ((head & 0xFF) == 0x29)
                near = njCnkSimpleMultiVertexVNDepthQueue(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else if ((head & 0xFF) == 0x2C)
                near = njCnkSimpleMultiVertexVNNFDepthQueue(0.0f, 0.0f, 0.0f, 0.0f, &st, head, screen);
            else if ((head & 0xFF) == 0x2A)
                near = njCnkSimpleMultiVertexVND8DepthQueue(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else
                near = count;
        }
        nj_cnk_near += near;
        if ((head & 0xFF00) == 0x200 || (head & 0xFF) != 0x2C)
            nj_cnk_total += count;
        list += size * 2 - 2;
    }
    return 0;
}

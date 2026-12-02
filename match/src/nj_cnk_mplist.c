/* nj_cnk_mplist.c: the multi-light Easy chunk model's polygon list (njCnkEasyMultiPlist) and model draw
   (njCnkEasyMultiDrawModel; the object tree's njCnkEasyMultiDrawObject, in nj_cnk_object.c, hands it to
   njCnkTransformObject). The list's chunks are those of nj_cnk_plist.c's (1 blend, 4 cache, 5 use the cache, 8 to 15 tiny:
   the texture, 16 to 63 material, 64 to 66 strips, 0xFF end), but a bump texture is not known here (a tiny chunk is the head
   and its one word), and the material goes to nj_cnk_multi_diffuse and nj_cnk_multi_ambient (no specular). A strip chunk is
   drawn when not every vertex is behind the near clip (near under nj_cnk_total): the colour mode and the vertex start by the
   flag byte (bit 3 translucent, bit 1, bit 5 the flat model; with the depth queue on bit 3 is set), then the strip routine,
   with the material's colour factors: diffuse and, unless the flag byte has bit 2 (ignore ambient), the ambient times the
   multi-light set's ambient colour. */
#include "sdk.h"
#include "nj_cnk_multi.h"

void njSetkmCnkBlendMode(Uint32 head);
Uint32 njSetkmCnkTextureNum(Uint32 tiny, Uint32 id);
void njCnkSetMaterial(Uint32 head, Sint16 *p, Float *diffuse, Float *ambient, Float *specular);
Uint32 *njStartVertexNonTexOpaque(void);
Uint32 *njStartVertexNonTexTrans(void);
Uint32 *njStartVertexTexOpaque(void);
Uint32 *njStartVertexTexTrans(void);
extern Uint32 _nj_constant_attr_and_;
extern Uint32 _nj_constant_attr_or_;
extern Uint32 _nj_flat_model_flag_;
extern Sint32 nj_cnk_depth;                 /* 8C130C48 */
extern Sint16 *nj_cnk_cache[256];           /* 8C130C4C */
extern Sint32 nj_cnk_near;
extern Sint32 nj_cnk_total;

Float nj_cnk_multi_diffuse[4];              /* 8C11EA78: the material's diffuse colour (a r g b) */
Float nj_cnk_multi_ambient[4];              /* 8C11EA88: its ambient colour */

/* 8C041D60: njCnkEasyMultiPlist(p, near, vbuf): runs the polygon list p. near is the vertices not in front of the near clip
   (0: not clipped). */
void njCnkEasyMultiPlist(Sint16 *p, Sint32 near, Float *vbuf)
{
    Sint32 head, type, size, flags, mode;
    Uint32 colormode;
    Uint32 *out, *ret;
    Float *amb = (Float *)((Uint8 *)nj_mat_a + 0x54);
    Float m0, m1, m2, m3, o0, o1, o2, scale;

    for (;;) {
        head = *p++;
        if (head == 0xFF)
            return;
        type = head & 0xFF;
        if (type < 8) {
            if (type == 1) {
                njSetkmCnkBlendMode(head);
            } else if (type == 2 || type == 3) {
            } else if (type == 4) {
                nj_cnk_cache[(head >> 8) & 0xFF] = p;
                nj_cnk_depth++;
                return;
            } else if (type == 5) {
                njCnkEasyMultiPlist(nj_cnk_cache[(head >> 8) & 0xFF], near, vbuf);
                nj_cnk_depth--;
            }
        } else if (type < 0x10) {
            njSetkmCnkTextureNum(head, *p++);
        } else if (type < 0x40) {
            size = *p++;
            njCnkSetMaterial(head, p, nj_cnk_multi_diffuse, nj_cnk_multi_ambient, 0);
            p += size;
        } else {
            size = (Uint16)*p++;
            flags = *p++;
            if (near < nj_cnk_total) {
                if (nj_flags & 0x800)
                    head = (head & _nj_constant_attr_and_) | _nj_constant_attr_or_;
                mode = (Sint16)head >> 8;
#ifndef __MWERKS__
                cnk_easy_both = mode & 0x18;        /* (nj_cnk.h, ika_draw_cull: two-sided, or use alpha) */
#endif
                if (nj_cnk_dq.on != 0)
                    mode |= 8;
                _nj_flat_model_flag_ = mode & 0x20;
                ret = 0;
                if (type == 0x41 || type == 0x42) {
                    if ((mode & 8) == 0) {
                        if ((mode & 2) == 0)
                            colormode = ((mode & 0x20) == 0) ? 0x8001E : 0x8001C;
                        else
                            colormode = ((mode & 0x20) == 0) ? 0x8001A : 0x80018;
                        njSetkmColorMode(colormode);
                        out = njStartVertexTexOpaque();
                    } else {
                        if ((mode & 2) == 0)
                            colormode = ((mode & 0x20) == 0) ? 0x210001E : 0x210001C;
                        else
                            colormode = ((mode & 0x20) == 0) ? 0x210001A : 0x2100018;
                        njSetkmColorMode(colormode);
                        out = njStartVertexTexTrans();
                    }
                    scale = (type == 0x41) ? 0.00390625f : 0.0009765625f;
                    m0 = nj_cnk_multi_diffuse[0];
                    if ((mode & 4) != 0) {
                        m1 = 0.0f;
                        m2 = 0.0f;
                        m3 = 0.0f;
                    } else {
                        m3 = nj_cnk_multi_ambient[3] * amb[2];
                        m2 = nj_cnk_multi_ambient[2] * amb[1];
                        m1 = nj_cnk_multi_ambient[1] * amb[0];
                    }
                    if (near == 0)
                        ret = njCnkEasyMultiTexture(m0, m1, m2, m3, scale, p, vbuf, flags, out);
                    else
                        ret = njCnkEasyMultiTextureClip(m0, m1, m2, m3, scale, p, vbuf, flags, out);
                } else if (type == 0x40) {
                    if ((mode & 8) == 0) {
                        njSetkmColorMode(((mode & 0x20) == 0) ? 0x80012 : 0x80010);
                        out = njStartVertexNonTexOpaque();
                    } else {
                        njSetkmColorMode(((mode & 0x20) == 0) ? 0x2100012 : 0x2100010);
                        out = njStartVertexNonTexTrans();
                    }
                    m0 = nj_cnk_multi_diffuse[0];
                    m1 = nj_cnk_multi_diffuse[1];
                    m2 = nj_cnk_multi_diffuse[2];
                    m3 = nj_cnk_multi_diffuse[3];
                    if ((mode & 4) != 0) {
                        o0 = 0.0f;
                        o1 = 0.0f;
                        o2 = 0.0f;
                    } else {
                        o2 = nj_cnk_multi_ambient[3] * amb[2];
                        o1 = nj_cnk_multi_ambient[2] * amb[1];
                        o0 = nj_cnk_multi_ambient[1] * amb[0];
                    }
                    if (near == 0)
                        ret = njCnkEasyMultiPolygon(m0, m1, m2, m3, o0, o1, o2, p, vbuf, flags, out);
                    else
                        ret = njCnkEasyMultiPolygonClip(m0, m1, m2, m3, o0, o1, o2, p, vbuf, flags, out);
                }
                if (ret != 0)
                    njEndVertex((Uint32)ret);
            }
            p += size - 1;
        }
    }
}

/* 8C042332: njCnkEasyMultiDrawModel(model): the model draw routine of njCnkEasyMultiDrawObject: with the clip flag (nj_flags
   bit 8) and a radius, a model off the view is left out (returns -1); else the depth queue is on when nj_flags bit 6 is set
   and the model's centre (in view space) plus its radius is deeper than the depth queue's start; the vertex list (to the
   vertex buffer) and the polygon list. */
Sint32 njCnkEasyMultiDrawModel(NJS_CNK_MODEL *model)
{
    NJS_POINT3 c;
    Float *vbuf;

    if ((nj_flags & 0x100) && model->r > 0.0f) {
        if (njCnkModelClip(model) != 0)
            return -1;
    }
    nj_cnk_dq.on = 0;
    if (nj_flags & 0x40) {
        njCalcPoint(0, &model->center, &c);
        if (nj_cnk_dq.near_z < c.z + model->r)
            nj_cnk_dq.on = 1;
    }
    vbuf = (Float *)_nj_vertex_buf_;
    if (model->vlist != 0)
        njCnkEasyMultiVlist((Sint16 *)model->vlist, vbuf);
    if (model->plist != 0)
        njCnkEasyMultiPlist(model->plist, nj_cnk_near, vbuf);
    return 0;
}

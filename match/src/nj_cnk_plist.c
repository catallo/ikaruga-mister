/* nj_cnk_plist.c: the Easy chunk model's polygon list (njCnkEasyPlist) and the model draw routine that runs the vertex
   list, the polygon list and the clip test (njCnkEasyDrawModel; what njCnkEasyDrawObject hands to njCnkTransformObject).
   A polygon list is a run of chunks: a 16-bit head (the type in the low byte, the flags above it) and for some a body:
     0 null, 2, 3: nothing         1 blend: the head's flags are the blend (njSetkmCnkBlendMode)
     4 cache: the pointer after it is kept (under the head's flag byte) and the list ends
     5 use the cache: the kept list of that number is run here
     8 to 15 tiny: the texture (id in the next word); a bump texture (type 4) with the next word's bits 3 or 4 has six more
       words (16-bit, over 32767) which are kept in nj_cnk_bump_f
     16 to 63 material: size in words, then the colours (njCnkSetMaterial); the diffuse is kept too
     64 to 66 strips: size, the strips' flags (count, user words), the strips: 64 plain, 65 textured (u, v over 256), 66
       textured (over 1024); drawn when not every vertex is behind the near clip (nj_cnk_near under nj_cnk_total), by
       the clipped writers when some are
     0xFF end. */
#include "sdk.h"
#include "nj_cnk.h"

void njSetkmCnkBlendMode(Uint32 head);
Uint32 njSetkmCnkTextureNum(Uint32 tiny, Uint32 id);
void njCnkSetMaterial(Uint32 head, Sint16 *p, Float *diffuse, Float *ambient, Float *specular);
Uint32 *njStartVertex(Int mode);
Uint32 *njStartVertexIntensity(Int mode, Uint32 *c, Uint32 *o);
Uint32 *njCnkEasyPolygonClip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkEasyTextureClip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkEasyTextureBump(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkEasyTextureBumpClip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
extern Float _nj_lcolor_easy[4];
extern Uint32 _nj_constant_attr_and_;
extern Uint32 _nj_constant_attr_or_;
extern Uint32 _nj_flat_model_flag_;

Float nj_cnk_easy_diffuse[4] = { 1.0f, 1.0f, 1.0f, 1.0f };     /* 8C0D8380: the material's diffuse colour (a r g b) */
Float nj_cnk_easy_specular[4] = { 0.0f, 0.0f, 0.0f, 0.0f };    /* 8C0D8390: its specular colour */

Sint32 nj_cnk_bump;                         /* 8C11EA74: the texture is a bump map (the six words below are set) */
Float nj_cnk_bump_f[6];                     /* 8C11F008: a bump texture's six words */
Uint32 nj_cnk_vtype;                        /* 8C11F004: the head the vertex lists ended with (njCnkEasyVlist's return) */
Sint32 nj_cnk_depth;                        /* 8C130C48: how many polygon lists are kept */
Sint16 *nj_cnk_cache[256];                  /* 8C130C4C: the kept lists, by the flag byte of the cache chunk */

/* 8C041768: njCnkEasyPlist(p, vtype, near, vbuf): runs the polygon list p. vtype is the vertex list's last head (0x23: the
   vertices have colours, else an intensity), near the vertices not in front of the near clip (0: not clipped). */
void njCnkEasyPlist(Sint16 *p, Sint32 vtype, Sint32 near, Float *vbuf)
{
    Sint32 head;
    Sint32 type;
    Sint32 sz, flags;
    Uint32 mode;
    Uint32 *out, *ret;
    Float scale;
    Float col[4];
    Sint16 *q;

    nj_cnk_bump = 0;
    for (;;) {
        head = *p++;
        if ((Uint16)head == 0xFF)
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
                njCnkEasyPlist(nj_cnk_cache[(head >> 8) & 0xFF], vtype, near, vbuf);
                nj_cnk_depth--;
            }
        } else if (type < 0x10) {
            q = p++;
            ret = (Uint32 *)njSetkmCnkTextureNum(head, *q);
            nj_cnk_bump = 0;
            if ((Uint8)(Uint32)ret == 4 && (*p & 0x18) != 0) {
                nj_cnk_bump_f[0] = (Float)p[2] / 32767.0f;
                nj_cnk_bump_f[1] = (Float)p[3] / 32767.0f;
                nj_cnk_bump_f[2] = (Float)p[4] / 32767.0f;
                nj_cnk_bump_f[3] = (Float)p[5] / 32767.0f;
                nj_cnk_bump_f[4] = (Float)p[6] / 32767.0f;
                nj_cnk_bump_f[5] = (Float)p[7] / 32767.0f;
                nj_cnk_bump = 1;
                p += 8;
            }
        } else if (type < 0x40) {
            sz = *p++;
            njCnkSetMaterial(head, p, nj_cnk_easy_diffuse, 0, nj_cnk_easy_specular);
            _nj_lcolor_easy[0] = nj_cnk_easy_diffuse[0];
            p += sz;
        } else {
            Uint16 size = (Uint16)*p++;
            flags = *p++;
            if (near < nj_cnk_total) {
                if (nj_flags & 0x800)
                    head = (Uint16)((head & _nj_constant_attr_and_) | _nj_constant_attr_or_);
                mode = ((Sint16)head >> 8) & 0x2A;
                _nj_flat_model_flag_ = mode & 0x20;
                ret = 0;
#ifndef __MWERKS__
                cnk_easy_both = ((Sint16)head >> 8) & 0x18;     /* (nj_cnk.h, ika_draw_cull: two-sided, or use alpha) */
#endif
                if (type == 0x41 || type == 0x42) {
                    scale = (type == 0x41) ? 0.00390625f : 0.0009765625f;
                    if (nj_cnk_bump == 0) {
                        if (vtype == 0x23)
                            out = njStartVertex(mode | 3);
                        else
                            out = njStartVertexIntensity(mode | 0x11, (Uint32 *)_nj_lcolor_easy,
                                                         (Uint32 *)nj_cnk_easy_specular);
                        ret = (near == 0) ? njCnkEasyTexture(scale, p, vbuf, flags, out)
                                          : njCnkEasyTextureClip(scale, p, vbuf, flags, out);
                    } else {
                        if ((mode & 8) == 0) {
                            njSetkmColorMode(0x8000C);
                            out = njStartVertexTexOpaque();
                        } else {
                            njSetkmColorMode(0x210000C);
                            out = njStartVertexTexTrans();
                        }
                        ret = (near == 0) ? njCnkEasyTextureBump(scale, p, vbuf, flags, out)
                                          : njCnkEasyTextureBumpClip(scale, p, vbuf, flags, out);
                    }
                } else if (type == 0x40) {
                    if (vtype == 0x23) {
                        out = njStartVertex(mode);
                    } else {
                        col[0] = nj_cnk_easy_diffuse[0];
                        col[1] = nj_cnk_easy_diffuse[1] * _nj_lcolor_easy[1];
                        col[2] = nj_cnk_easy_diffuse[2] * _nj_lcolor_easy[2];
                        col[3] = nj_cnk_easy_diffuse[3] * _nj_lcolor_easy[3];
                        out = njStartVertexIntensity(mode | 0x10, (Uint32 *)col, (Uint32 *)nj_cnk_easy_specular);
                    }
                    ret = (near == 0) ? njCnkEasyPolygon(p, vbuf, flags, out)
                                      : njCnkEasyPolygonClip(p, vbuf, flags, out);
                }
                if (ret != 0)
                    njEndVertex((Uint32)ret);
            }
            p += size - 1;
        }
    }
}

/* the model draw routine (8C041CD2): njCnkEasyDrawModel(model): with the clip flag (nj_flags bit 8) and a radius, a
   model off the view is left out (returns -1); else the vertex list (to the vertex buffer) and the polygon list. The
   list's last head is kept (nj_cnk_vtype) and handed to the polygon list with the near count, and the vertex buffer. */
Sint32 njCnkEasyDrawModel(NJS_CNK_MODEL *model)
{
    Float *vbuf;
    Sint32 vtype = 0;
    Sint32 near;

    if ((nj_flags & 0x100) && model->r > 0.0f) {
        if (njCnkModelClip(model) != 0)
            return -1;
    }
    vbuf = (Float *)_nj_vertex_buf_;
    if (model->vlist != 0)
        vtype = njCnkEasyVlist((Sint16 *)model->vlist, vbuf);
    near = nj_cnk_near;
    if (model->plist != 0) {
        nj_cnk_vtype = vtype;
        njCnkEasyPlist(model->plist, vtype, near, vbuf);
    }
    return 0;
}

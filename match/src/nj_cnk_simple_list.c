/* nj_cnk_simple_list.c: the Simple chunk model's lists for the single light: the polygon list (njCnkSimplePlist, 8C042424)
   and the vertex list walker (njCnkSimpleVlist, 8C042BB6), the sibling of nj_cnk_vlist.c's njCnkEasyVlist. A chunk's vertices go by their type to the Simple vertex routines through
   the table _njCnkVertexFuncTableS (8 bytes an entry, indexed by the type less 0x20: the routine's address, then a flag word,
   1 when the vertices carry an intensity, 0 when they carry colours); the type 0x2C (weighted vertices) goes to
   njCnkSimpleVertexVNNF. The routine's flag word is kept at nj_cnk_simple_intens. */
#include "sdk.h"
#include "nj_cnk_simple.h"

extern Int _nj_calc_vertex_;              /* 8C11EB7C: the frame's vertex count */

typedef struct {
    Sint32 (*fn)(NJ_CNK_LIGHT_E *light);    /* the vertex routine of the type (0: none) */
    Uint32 intens;                          /* 1: the vertices carry an intensity; 0: colours */
} NJ_CNK_VFUNC;
extern NJ_CNK_VFUNC _njCnkVertexFuncTableS[];   /* 8C0D83D0 */

Uint32 nj_cnk_simple_intens;                /* 8C11EA98: the flag word of the last vertex chunk's type (the polygon list reads it) */

/* the polygon list's data and callees */
extern Sint32 nj_cnk_depth;                 /* 8C130C48 */
extern Sint16 *nj_cnk_cache[256];           /* 8C130C4C */
extern Sint32 nj_cnk_near;                  /* 8C130C40 */
extern Sint32 nj_cnk_total;                 /* 8C130C44 */
extern Uint32 nj_flags;                     /* 8C11EB6C */
extern Uint32 _nj_constant_attr_and_;       /* 8C11EB88 */
extern Uint32 _nj_constant_attr_or_;        /* 8C11EB8C */
extern Uint32 _nj_flat_model_flag_;         /* 8C0DA478 */
extern Float _nj_lcolor_simple[4];          /* 8C0DA8C0 */
extern Uint8 _njCnkFunctionS[];             /* 8C0D8468: the strip writers' table, a 32-byte row by the head's flag byte */
extern Uint8 _njCnkFunctionClipS[];         /* 8C0D9468: the same for the clipped writers */
extern Uint32 _njCnkBumpFunctionS;          /* 8C0DA468: the bump texture's strip writer (its address) */
extern Uint32 _njCnkBumpFunctionClipS;      /* 8C0DA46C: the bump texture's clipped strip writer */
extern Float nj_cnk_simple_diffuse[4];      /* 8C0D83A0: the material's diffuse colour (a r g b) */
extern Float nj_cnk_simple_specular[4];     /* 8C0D83C0: the material's specular colour */
void njSetkmCnkBlendMode(Uint32 head);
Uint32 njSetkmCnkTextureNum(Uint32 tiny, Uint32 id);
void njCnkSetMaterial(Uint32 head, Sint16 *p, Float *diffuse, Float *ambient, Float *specular);

Sint32 nj_cnk_simple_bump;                  /* 8C11EA9C: the texture is a bump map (the six words below are set) */
Float nj_cnk_simple_bump_f[6];              /* 8C11F020: a bump texture's six words, over 32767 */


/* 8C042424: njCnkSimplePlist(p, near, vbuf): runs the polygon list p of a Simple model with the single light: the blend,
   texture and material chunks set the mode and the colours; a cache chunk keeps the rest of the list; the strip chunks
   (64 to 66) are drawn by the strip writers chosen by the head's flag byte (the colour words, the textures, the bump
   texture's six words), clipped when some vertices are behind the near clip (near under nj_cnk_total). */
typedef Uint32 *(*NJ_CNK_STRIP_TEX)(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
typedef Uint32 *(*NJ_CNK_STRIP_SCALE)(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
typedef Uint32 *(*NJ_CNK_STRIP_AMB)(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
typedef Uint32 *(*NJ_CNK_STRIP_PLAIN)(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* a table row's word at offset OFF: the rows are 32 bytes, by the head's flag byte (row = byte * 32) */
#define CNK_ROW_WORD(TAB, ROW, OFF) (*(Uint32 *)((TAB) + (ROW) + (OFF)))

/* the start colours (a r g b) of the intensity starts: the diffuse; the diffuse times the light's colour (k 1 to 3); the
   light's colour; one */
#define CNK_COL_DIFF(C) { (C)[0] = nj_cnk_simple_diffuse[0]; (C)[1] = nj_cnk_simple_diffuse[1]; \
    (C)[2] = nj_cnk_simple_diffuse[2]; (C)[3] = nj_cnk_simple_diffuse[3]; }
#define CNK_COL_LIT(C) { (C)[0] = nj_cnk_simple_diffuse[0]; (C)[1] = nj_cnk_simple_diffuse[1] * _nj_lcolor_simple[1]; \
    (C)[2] = nj_cnk_simple_diffuse[2] * _nj_lcolor_simple[2]; (C)[3] = nj_cnk_simple_diffuse[3] * _nj_lcolor_simple[3]; }
#define CNK_COL_LC(C) { (C)[0] = nj_cnk_simple_diffuse[0]; (C)[1] = _nj_lcolor_simple[1]; \
    (C)[2] = _nj_lcolor_simple[2]; (C)[3] = _nj_lcolor_simple[3]; }
#define CNK_COL_ONE(C) { (C)[0] = nj_cnk_simple_diffuse[0]; (C)[1] = 1.0f; (C)[2] = 1.0f; (C)[3] = 1.0f; }

void njCnkSimplePlist(Sint16 *p, Sint32 near, Float *vbuf)
{
    Sint32 head, type, hf, sf, sz, row, i;
    Uint32 intens, tex;
    Uint32 *out, *ret;
    Float col[4];
    Float ambient;
    Sint16 *q;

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
                njCnkSimplePlist(nj_cnk_cache[(head >> 8) & 0xFF], near, vbuf);
                nj_cnk_depth--;
            }
        } else if (type < 16) {
            nj_cnk_simple_bump = 0;
            q = p++;
            tex = njSetkmCnkTextureNum((Uint32)head, (Uint32)*q);
            if ((Uint8)tex == 4 && (*p & 0x18) != 0) {
                for (i = 0; i < 6; i++)
                    nj_cnk_simple_bump_f[i] = (Float)p[2 + i] / 32767.0f;
                nj_cnk_simple_bump = 1;
                p += 8;
            }
        } else if (type < 64) {
            sz = *p++;
            njCnkSetMaterial((Uint32)head, p, nj_cnk_simple_diffuse, 0, nj_cnk_simple_specular);
            p += sz;
        } else {
            Uint16 size = (Uint16)*p++;
            sf = *p++;
            if (near < nj_cnk_total) {
                if (nj_flags & 0x800)
                    head = (Sint16)(((Uint32)head & _nj_constant_attr_and_) | _nj_constant_attr_or_);
                hf = head >> 8;
                _nj_flat_model_flag_ = 0;
                if (hf & 0x20)
                    _nj_flat_model_flag_ = 1;
                ambient = (hf & 4) ? 0.0f : nj_cnk_simple_light.ambient;
                if (hf & 1)
                    ambient = 1.0f;
                intens = nj_cnk_simple_intens;
                row = hf * 32;
                ret = 0;
                if (type == 65 || type == 66) {
                    if (nj_cnk_simple_bump == 0) {
                        if (intens != 0) {
                            if (nj_flags & 0x200) {
                                if (hf & 1) CNK_COL_ONE(col) else CNK_COL_LC(col)
                            } else {
                                if (hf & 1) CNK_COL_DIFF(col) else CNK_COL_LIT(col)
                            }
                            njSetkmColorMode(CNK_ROW_WORD(_njCnkFunctionS, row, 0x10));
                            if (hf & 8)
                                out = (hf & 2) ? njStartVertexTexTransIntens(col) : njStartVertexTexTransIntensH(col, nj_cnk_simple_specular);
                            else
                                out = (hf & 2) ? njStartVertexTexOpaqueIntens(col) : njStartVertexTexOpaqueIntensH(col, nj_cnk_simple_specular);
                            if (near == 0)
                                ret = ((NJ_CNK_STRIP_TEX)CNK_ROW_WORD(_njCnkFunctionS, row, 0x18))(ambient,
                                    (type == 65) ? 0.00390625f : 0.0009765625f, p, vbuf, sf, out);
                            else
                                ret = ((NJ_CNK_STRIP_TEX)CNK_ROW_WORD(_njCnkFunctionClipS, row, 0x18))(ambient,
                                    (type == 65) ? 0.00390625f : 0.0009765625f, p, vbuf, sf, out);
                        } else {
                            njSetkmColorMode(CNK_ROW_WORD(_njCnkFunctionS, row, 0x14));
                            out = (hf & 8) ? njStartVertexTexTrans() : njStartVertexTexOpaque();
                            if (near == 0)
                                ret = ((NJ_CNK_STRIP_SCALE)CNK_ROW_WORD(_njCnkFunctionS, row, 0x1c))(
                                    (type == 65) ? 0.00390625f : 0.0009765625f, p, vbuf, sf, out);
                            else
                                ret = ((NJ_CNK_STRIP_SCALE)CNK_ROW_WORD(_njCnkFunctionClipS, row, 0x1c))(
                                    (type == 65) ? 0.00390625f : 0.0009765625f, p, vbuf, sf, out);
                        }
                    } else {
                        if (hf & 8) {
                            njSetkmColorMode(0x210000C);
                            _nj_lcolor_simple[0] = nj_cnk_simple_diffuse[0];
                            out = njStartVertexTexTrans();
                        } else {
                            njSetkmColorMode(0x8000C);
                            out = njStartVertexTexOpaque();
                        }
                        if (near == 0)
                            ret = ((NJ_CNK_STRIP_TEX)_njCnkBumpFunctionS)(ambient,
                                (type == 65) ? 0.00390625f : 0.0009765625f, p, vbuf, sf, out);
                        else
                            ret = ((NJ_CNK_STRIP_TEX)_njCnkBumpFunctionClipS)(ambient,
                                (type == 65) ? 0.00390625f : 0.0009765625f, p, vbuf, sf, out);
                    }
                } else if (type == 64) {
                    if ((hf & 0x40) == 0) {
                        if (intens == 0) {
                            njSetkmColorMode(CNK_ROW_WORD(_njCnkFunctionS, row, 4));
                            out = (hf & 8) ? njStartVertexNonTexTrans() : njStartVertexNonTexOpaque();
                            if (near == 0)
                                ret = ((NJ_CNK_STRIP_PLAIN)CNK_ROW_WORD(_njCnkFunctionS, row, 0xc))(p, vbuf, sf, out);
                            else
                                ret = ((NJ_CNK_STRIP_PLAIN)CNK_ROW_WORD(_njCnkFunctionClipS, row, 0xc))(p, vbuf, sf, out);
                        } else {
                            if (hf & 4) CNK_COL_DIFF(col) else CNK_COL_LIT(col)
                            njSetkmColorMode(CNK_ROW_WORD(_njCnkFunctionS, row, 0));
                            out = (hf & 8) ? njStartVertexNonTexTransIntens(col) : njStartVertexNonTexOpaqueIntens(col);
                            if (near == 0)
                                ret = ((NJ_CNK_STRIP_AMB)CNK_ROW_WORD(_njCnkFunctionS, row, 8))(ambient, p, vbuf, sf, out);
                            else
                                ret = ((NJ_CNK_STRIP_AMB)CNK_ROW_WORD(_njCnkFunctionClipS, row, 8))(ambient, p, vbuf, sf, out);
                        }
                    } else {
                        if (intens == 0) {
                            njSetkmColorMode(CNK_ROW_WORD(_njCnkFunctionS, row, 4));
                            out = (hf & 8) ? njStartVertexTexTrans() : njStartVertexTexOpaque();
                            if (near == 0)
                                ret = ((NJ_CNK_STRIP_PLAIN)CNK_ROW_WORD(_njCnkFunctionS, row, 0xc))(p, vbuf, sf, out);
                            else
                                ret = ((NJ_CNK_STRIP_PLAIN)CNK_ROW_WORD(_njCnkFunctionClipS, row, 0xc))(p, vbuf, sf, out);
                        } else {
                            if (hf & 1) CNK_COL_DIFF(col) else CNK_COL_LIT(col)
                            njSetkmColorMode(CNK_ROW_WORD(_njCnkFunctionS, row, 0));
                            if (hf & 8)
                                out = (hf & 2) ? njStartVertexTexTransIntens(col) : njStartVertexTexTransIntensH(col, nj_cnk_simple_specular);
                            else
                                out = (hf & 2) ? njStartVertexTexOpaqueIntens(col) : njStartVertexTexOpaqueIntensH(col, nj_cnk_simple_specular);
                            if (near == 0)
                                ret = ((NJ_CNK_STRIP_AMB)CNK_ROW_WORD(_njCnkFunctionS, row, 8))(ambient, p, vbuf, sf, out);
                            else
                                ret = ((NJ_CNK_STRIP_AMB)CNK_ROW_WORD(_njCnkFunctionClipS, row, 8))(ambient, p, vbuf, sf, out);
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

/* 8C042BB6: njCnkSimpleVlist(list, vbuf): the vertex chunks of a model's vertex list to the screen-vertex buffer at vbuf (32
   bytes an entry), with the single light. A chunk is a 16-bit head (its type in the low byte; 0x8000 means it continues the
   last list's totals), its size in words, the index of its first vertex and the vertex count, then the vertices; the list
   ends at a head of 0xFF. The chunk's list record (count, source, buffer entry, store-queue address) is kept at the light's
   vertex list (SIMPLE_VLIST), and _nj_calc_vertex_ grows by the count. A type 0x2C chunk goes to njCnkSimpleVertexVNNF, any
   other with a routine in the table to that; a type with none counts as near (not in front) by its count. The near total
   (nj_cnk_near) and the total (nj_cnk_total) grow as njCnkEasyVlist's do. */
void njCnkSimpleVlist(Sint16 *list, Float *vbuf)
{
    Uint16 hw;
    Uint32 head, type;
    Sint32 size, index, count, near;
    NJ_CNK_VLIST *vl = SIMPLE_VLIST(&nj_cnk_simple_light);

    for (;;) {
        hw = (Uint16)*list++;
        if (hw == 0xFF)
            return;
        size = (Uint16)*list++;
        index = *list++;
        count = *list++;
        if ((hw & 0x8000) == 0) {
            nj_cnk_near = 0;
            nj_cnk_total = 0;
        }
        head = hw & 0x7FFF;
        vl->count = count;
        vl->src = (Float *)list;
        vl->dst_c = vbuf + index * 8;
        vl->dst = (Float *)njSqAddress((Uint32)vl->dst_c);
        _nj_calc_vertex_ += count;
        type = head & 0xFF;
        if (type == 0x2C) {
            near = njCnkSimpleVertexVNNF(&nj_cnk_simple_light, head);
        } else if (_njCnkVertexFuncTableS[(Sint32)type - 0x20].fn != 0) {
            near = _njCnkVertexFuncTableS[(Sint32)type - 0x20].fn(&nj_cnk_simple_light);
        } else {
            near = count;
        }
        nj_cnk_simple_intens = _njCnkVertexFuncTableS[(Sint32)type - 0x20].intens;
        nj_cnk_near += near;
        if ((head & 0x7F00) == 0x200 || type != 0x2C)
            nj_cnk_total += count;
        list += size * 2 - 2;
    }
}

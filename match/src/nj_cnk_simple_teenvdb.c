/* nj_cnk_simple_teenvdb.c: the Simple environment-mapped texture strips, double-sided (nj_cnk_simple_teenv.c's, but no
   triangle is culled): a triangle that faces the viewer (0 > the cross product times the winding sign) is written as
   there, one that does not is written as its back: the lighting is the ambient less the entry's intensity (at least the
   ambient) and the specular is negated. The strip is cut where the facing changes: the run of the other kind is closed
   with the vertex it still owes (the end header 0xF0000000), and the other begun. The counts are as nj_cnk_simple_teenv.c's. */
#include "sdk.h"
#include "nj_cnk_simple_te.h"

/* the strips of both routines (the function's body: SC is 1 with the uv scroll on, else 0) */
#define TE_ENV_DB(SC) { \
    Sint32 nstrips = flags & 0x3FFF; \
    Sint32 skip = ((Uint32)flags >> 14) & 3; \
    Uint32 o = (Uint32)out; \
    Sint32 draw = 0, calc = 0; \
    Sint32 n, frun, brun; \
    Float *v0, *v1, *v2; \
    Float sign, cross; \
    Float su = 0.0f, sv = 0.0f; \
    Uint32 fl = nj_flags; \
    if (SC) { \
        su = _nj_uv_scroll_u_ + 0.5f; \
        sv = _nj_uv_scroll_v_ + 0.5f; \
    } \
    do { \
        n = *p++; \
        v0 = vbuf + (*p++) * 8; \
        p += 2; \
        sign = 1.0f; \
        if (fl & 0x80000000) \
            sign = -1.0f; \
        if (n < 0) { \
            n = -n; \
            sign = -sign; \
        } \
        v1 = vbuf + (*p++) * 8; \
        p += 2; \
        calc += n; \
        n -= 2; \
        frun = 0; \
        brun = 0; \
        do { \
            v2 = vbuf + (*p++) * 8; \
            p += 2; \
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign; \
            if (0.0f > cross) { \
                if (brun != 0) { \
                    brun++; \
                    TEBLOCKB(o, v1, 0xF0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                    draw += brun; \
                    brun = 0; \
                } \
                if (frun == 0) { \
                    TEBLOCK(o, v0, 0xE0000000, TEU(v0, SC), TEV(v0, SC), ambient); \
                    frun++; \
                } \
                TEBLOCK(o, v1, 0xE0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                frun++; \
            } else { \
                if (frun != 0) { \
                    frun++; \
                    TEBLOCK(o, v1, 0xF0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                    draw += frun; \
                    frun = 0; \
                } \
                if (brun == 0) { \
                    TEBLOCKB(o, v0, 0xE0000000, TEU(v0, SC), TEV(v0, SC), ambient); \
                    brun++; \
                } \
                TEBLOCKB(o, v1, 0xE0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                brun++; \
            } \
            sign = -sign; \
            n--; \
            v0 = v1; \
            p += skip; \
            v1 = v2; \
        } while (n != 0); \
        if (frun != 0) { \
            TEBLOCK(o, v2, 0xF0000000, TEU(v2, SC), TEV(v2, SC), ambient); \
            draw += frun + 1; \
        } else if (brun != 0) { \
            TEBLOCKB(o, v2, 0xF0000000, TEU(v2, SC), TEV(v2, SC), ambient); \
            draw += brun + 1; \
        } \
        nstrips--; \
    } while (nstrips != 0); \
    _nj_draw_polygon_ += draw; \
    _nj_calc_polygon_ += calc; \
    return (Uint32 *)o; \
}

Uint32 *njCnkSimpleTextureEnvDbNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* 8C052D48: njCnkSimpleTextureEnvDb(ambient, strips, vbuf, flags, out): the strips of an environment texture chunk drawn
   on both sides: with the uv scroll on (nj_flags bit 17) in its own loop, else the routine below */
Uint32 *njCnkSimpleTextureEnvDb(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (nj_flags & 0x20000)
        TE_ENV_DB(1)
    return njCnkSimpleTextureEnvDbNoScroll(ambient, p, vbuf, flags, out);
}

/* 8C0530DC: _njCnkSimpleTextureEnvDb: the strips without the uv scroll */
Uint32 *njCnkSimpleTextureEnvDbNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
TE_ENV_DB(0)

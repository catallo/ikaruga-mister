/* nj_cnk_simple_teenvdbclip.c: the Simple double-sided environment-mapped texture strips with the near clip
   (nj_cnk_simple_teenvdb.c's, with nj_cnk_simple_teenvclip.c's near clip): a triangle with a vertex behind (the entry's zn
   below 1.0) is not written: the run in progress is closed with the vertex it owes, and, if some vertex is in front of
   1.0, the triangle is cut by njCnkSimpleTextureEnvDbNearClip (the ambient, the winding sign, the three entries, the
   store-queue address), which returns the next block. Otherwise as nj_cnk_simple_teenvdb.c. */
#include "sdk.h"
#include "nj_cnk_simple_te.h"

Uint32 *njCnkSimpleTextureEnvDbNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out);

#define LAST_SCROLL(Z) ((Z) > 1.0f)
#define LAST_PLAIN(Z) (!(1.0f > (Z)))

/* the strips of both routines (the function's body: SC is 1 with the uv scroll on, else 0; LAST is the near clip's test of the third vertex's zn) */
#define TE_ENV_DB_CLIP(SC, LAST) { \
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
            if (1.0f > v0[0] || 1.0f > v1[0] || 1.0f > v2[0]) { \
                if (brun != 0) { \
                    brun++; \
                    TEBLOCKB(o, v1, 0xF0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                    draw += brun; \
                    brun = 0; \
                } else if (frun != 0) { \
                    frun++; \
                    TEBLOCK(o, v1, 0xF0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                    draw += frun; \
                    frun = 0; \
                } \
                if (v0[0] > 1.0f || v1[0] > 1.0f || LAST(v2[0])) \
                    o = (Uint32)njCnkSimpleTextureEnvDbNearClip(ambient, sign, v0, v1, v2, (Uint32 *)o); \
                sign = -sign; \
                n--; \
                v0 = v1; \
                p += skip; \
                v1 = v2; \
                continue; \
            } \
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

Uint32 *njCnkSimpleTextureEnvDbClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* 8C0533A8: njCnkSimpleTextureEnvDbClip(ambient, strips, vbuf, flags, out): the strips of a double-sided environment
   texture chunk with the near clip: with the uv scroll on (nj_flags bit 17) in its own loop, else the routine below */
Uint32 *njCnkSimpleTextureEnvDbClip(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (nj_flags & 0x20000)
        TE_ENV_DB_CLIP(1, LAST_SCROLL)
    return njCnkSimpleTextureEnvDbClipNoScroll(ambient, p, vbuf, flags, out);
}

/* 8C053A5C: _njCnkSimpleTextureEnvDbClip: the strips without the uv scroll */
Uint32 *njCnkSimpleTextureEnvDbClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
TE_ENV_DB_CLIP(0, LAST_PLAIN)

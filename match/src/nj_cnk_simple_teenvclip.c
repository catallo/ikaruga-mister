/* nj_cnk_simple_teenvclip.c: the Simple environment-mapped texture strips when some vertex may be behind the near clip
   (nj_cnk_simple_teenv.c's strips, with the near clip as nj_cnk_easyclip.c has it): a triangle with a vertex behind (the
   entry's zn, its word 0: not above 1.0 with the uv scroll on, below 1.0 without) is culled; and, if some vertex is still
   in front of 1.0, it is cut by njCnkSimpleTextureEnvNearClip (the ambient, the triangle's winding sign, the three entries,
   the store-queue address), which returns the next block. Otherwise as the routines of nj_cnk_simple_teenv.c. */
#include "sdk.h"
#include "nj_cnk_simple_te.h"

#define BEHIND_SCROLL(Z) (!((Z) > 1.0f))
#define BEHIND_PLAIN(Z) (1.0f > (Z))

/* the strips of both routines (the function's body: SC is 1 with the uv scroll on, else 0; BEHIND is its behind test) */
#define TE_ENV_CLIP(SC, BEHIND) { \
    Sint32 nstrips = flags & 0x3FFF; \
    Sint32 skip = ((Uint32)flags >> 14) & 3; \
    Uint32 o = (Uint32)out; \
    Sint32 draw = 0, calc = 0; \
    Sint32 n, run, near; \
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
        run = 0; \
        do { \
            v2 = vbuf + (*p++) * 8; \
            p += 2; \
            near = 0; \
            if (BEHIND(v0[0]) || BEHIND(v1[0]) || BEHIND(v2[0])) { \
                near = 1; \
                cross = 1.0f; \
            } else { \
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign; \
            } \
            if (0.0f > cross) { \
                if (run == 0) { \
                    TEBLOCK(o, v0, 0xE0000000, TEU(v0, SC), TEV(v0, SC), ambient); \
                    run++; \
                } \
                TEBLOCK(o, v1, 0xE0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                run++; \
            } else if (run != 0) { \
                run++; \
                TEBLOCK(o, v1, 0xF0000000, TEU(v1, SC), TEV(v1, SC), ambient); \
                draw += run; \
                run = 0; \
            } \
            if (near && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f)) \
                o = (Uint32)njCnkSimpleTextureEnvNearClip(ambient, sign, v0, v1, v2, (Uint32 *)o); \
            sign = -sign; \
            n--; \
            v0 = v1; \
            p += skip; \
            v1 = v2; \
        } while (n != 0); \
        if (run != 0) { \
            TEBLOCK(o, v2, 0xF0000000, TEU(v2, SC), TEV(v2, SC), ambient); \
            draw += run + 1; \
        } \
        nstrips--; \
    } while (nstrips != 0); \
    _nj_draw_polygon_ += draw; \
    _nj_calc_polygon_ += calc; \
    return (Uint32 *)o; \
}

Uint32 *njCnkSimpleTextureEnvClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* 8C0527BC: njCnkSimpleTextureEnvClip(ambient, strips, vbuf, flags, out): the strips of an environment texture chunk
   with the near clip: with the uv scroll on (nj_flags bit 17) in its own loop, else the routine below */
Uint32 *njCnkSimpleTextureEnvClip(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (nj_flags & 0x20000)
        TE_ENV_CLIP(1, BEHIND_SCROLL)
    return njCnkSimpleTextureEnvClipNoScroll(ambient, p, vbuf, flags, out);
}

/* 8C052AD8: _njCnkSimpleTextureEnvClip: the strips without the uv scroll */
Uint32 *njCnkSimpleTextureEnvClipNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
TE_ENV_CLIP(0, BEHIND_PLAIN)

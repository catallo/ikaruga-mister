/* nj_cnk_simple_teenv.c: the Simple chunk model's environment-mapped texture strips, not clipped (nj_cnk_simple_strip.c's
   polygon routine is the plain model): the strips' textured vertices have an index and a u and a v (ignored here): the
   texture coordinates are made from the screen vertex's rotated normal (its words 6 and 7), as u = x * 0.5 + 0.5 and
   v = y * 0.5 + 0.5; with the frame's uv scroll on (nj_flags bit 17) they are the scroll plus 0.5 plus 0.5 times that, in
   one product-sum. The triangles are culled and the blocks written as the polygon routine does, and a block is: 0 the
   header, 1 to 3 the entry's x, y, 1/zn, 4 u, 5 v, 6 the entry's intensity plus the ambient (at least the ambient),
   7 its specular. */
#include "sdk.h"
#include "nj_cnk_simple.h"
#include "nj_cnk_simple_te.h"

/* the strips of both routines (the function's body: SC is 1 with the uv scroll on, else 0), returning the next block */
#define TE_ENV(SC) { \
    Sint32 nstrips = flags & 0x3FFF; \
    Sint32 skip = ((Uint32)flags >> 14) & 3; \
    Uint32 o = (Uint32)out; \
    Sint32 draw = 0, calc = 0; \
    Sint32 n, run; \
    Float *v0, *v1, *v2; \
    Float sign, cross; \
    Float su = 0.0f, sv = 0.0f; \
    Uint32 fl = nj_flags; \
 \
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
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign; \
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

Uint32 *njCnkSimpleTextureEnvNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* 8C052358: njCnkSimpleTextureEnv(ambient, strips, vbuf, flags, out): the strips of an environment-mapped texture chunk:
   with the uv scroll on (nj_flags bit 17) in its own loop, else the routine below */
Uint32 *njCnkSimpleTextureEnv(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    if (nj_flags & 0x20000)
        TE_ENV(1)
    return njCnkSimpleTextureEnvNoScroll(ambient, p, vbuf, flags, out);
}

/* 8C0525C4: njCnkSimpleTextureEnvNoScroll: the strips without the uv scroll */
Uint32 *njCnkSimpleTextureEnvNoScroll(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    TE_ENV(0)
}

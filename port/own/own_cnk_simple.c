/* own_cnk_simple.c: the "Simple" chunk models drawn, the port's own (OWNLIB_PLAN.md): the calls njCnkSimpleDrawModel,
   njCnkSimpleDrawObject, njCnkSimpleMultiDrawModel and njCnkSimpleMultiDrawObject, in place of the 26 files
   match/src/nj_cnk_simple_*.c.

   The Simple models are the library's fuller way to light the same chunk format (own_cnk.c says what a chunk model
   is). With one light, a vertex's light is the normal, turned into the view, against the light's direction, kept
   with its 17th power (a highlight, which a textured chunk adds through the offset colour); a strip chunk adds the
   ambient and floors the sum at it, and a two-sided chunk lights a triangle seen from behind with the sign turned.
   With the light set (up to six lights, as own_cnk.c's multi-light models), the sum's three colours go through the
   material's diffuse and ambient at each corner, and the sum less one is the offset colour. Triangles facing away are
   left out here by the library itself.

   The arcade's library has some seventy strip writers for these, picked from a table by a chunk's attributes. The
   game's models come to few of them (counted over a whole play and the attract loop, with the decompiled library
   built to count: OWNLIB_PLAN.md): textured strips lit, textured strips with colours of their own, two-sided lit
   ones, plain lit ones, and for the light set textured ones and plain ones wrapped in the environment's picture.
   Those are here, each with the sums the decompiled files made, so that the two builds can be compared strip by
   strip. A chunk of any other kind (an environment map with one light, weighted vertices, a bump map, the depth
   queue's fade) is passed over and counted (own_cnk_undone: the run's last lines print it; the game gives none). */
#include "sdk.h"
#include <math.h>
#include "nj_draw2d.h"
#include "own.h"
#include "own_cnk.h"

typedef struct { Float x, y, z, neg_inten, ambient; } LIGHT;
extern LIGHT nj_cnk_simple_light;           /* the one light: its direction in the view, minus its strength, the ambient */
extern Float _nj_lcolor_simple[4];          /* its colour (a r g b) */
extern Float nj_cnk_simple_diffuse[4], nj_cnk_simple_specular[4];      /* the material, as the chunks left it */
extern Uint32 nj_mat_b[48];                 /* the light set (own_cnk.c says how it is laid out) */
extern Float _nj_uv_scroll_u_, _nj_uv_scroll_v_;
Float nj_cnk_simple_multi_diffuse[4], nj_cnk_simple_multi_ambient[4];

static Uint32 lit_vertices;                 /* the last vertex chunk's fifth words are light (else colours) */

/* the strips' attributes (NJD_FST_...) as the low bits of a chunk's flag byte */
#define AT_IGNORE_LIGHT     0x01
#define AT_IGNORE_SPECULAR  0x02
#define AT_IGNORE_AMBIENT   0x04
#define AT_USE_ALPHA        0x08
#define AT_DOUBLE_SIDE      0x10
#define AT_FLAT             0x20
#define AT_ENVIRONMENT      0x40

/* a screen vertex of the one-light models, 8 floats: the depth, x, y, 1/depth, its light or its colour word, the
   light's 17th power (0 for a colour), and the view's x and y (a lit one: its normal's x and minus its y) */
enum { S_DEPTH, S_X, S_Y, S_INV, S_LIGHT, S_SHINE, S_NX, S_NY, S_FLOATS };

/* ---- one light: the vertices ---- */

static Float pow17(Float d)
{
    Float p = d * d;
    p = p * p, p = p * p, p = p * p;
    return p * d;
}

/* count vertices of stride floats to out. own: where a vertex's own colour word is (0: none); lit: it has a normal
   after its place */
static Sint32 simple_to_screen(const Float *src, Float *out, Sint32 count, int stride, int lit, int own)
{
    const Float *m = own_matrix_cur();
    Float d[4], p[4], n[4], depth, inv, light;
    Sint32 near = 0;

    d[0] = nj_cnk_simple_light.x * nj_cnk_simple_light.neg_inten;
    d[1] = nj_cnk_simple_light.y * nj_cnk_simple_light.neg_inten;
    d[2] = nj_cnk_simple_light.z * nj_cnk_simple_light.neg_inten;
    d[3] = 0.0f;
    for (; count > 0; count--, src += stride, out += S_FLOATS) {
        own_cnk_through(m, src, 1.0f, p);
        depth = -p[2], inv = 1.0f / depth;
        out[S_DEPTH] = depth, out[S_INV] = inv;
        if (lit) {
            own_cnk_through(m, src + 3, 0.0f, n);
            n[3] = 0.0f;
            if (1.0f > depth)
                near++;
            light = dot4(d, n);
            out[S_X] = fused(inv, p[0] * _nj_screen_.xad, _nj_screen_.cx);
            out[S_Y] = fused(inv, p[1] * _nj_screen_.yad, _nj_screen_.cy);
            out[S_LIGHT] = light, out[S_SHINE] = pow17(light);
            out[S_NX] = n[0], out[S_NY] = -n[1];
        } else {
            if (!(depth > 1.0f))
                near++;
            out[S_X] = p[0] * _nj_screen_.xad * inv + _nj_screen_.cx;
            out[S_Y] = p[1] * _nj_screen_.yad * inv + _nj_screen_.cy;
            ((Uint32 *)out)[S_LIGHT] = own ? ((const Uint32 *)src)[own] : 0x3F800000;
            out[S_SHINE] = 0.0f;
            out[S_NX] = p[0], out[S_NY] = p[1];
        }
    }
    return near;
}

static void simple_vertices(const Sint16 *list, Float *vbuf)
{
    for (;;) {
        Uint32 head = (Uint16)*list++, kind;
        Sint32 size, count, near;
        const Float *src;
        Float *out;

        if (head == NJD_CE)
            return;
        size = (Uint16)*list++;
        out = vbuf + *list++ * S_FLOATS;
        count = *list++;
        src = (const Float *)list;
        if (!(head & 0x8000))
            nj_cnk_near = nj_cnk_total = 0;
        head &= 0x7FFF;
        kind = head & 0xFF;
        _nj_calc_vertex_ += count;
        switch (kind) {
        case NJD_CV:    near = simple_to_screen(src, out, count, 3, 0, 0); break;
        case NJD_CV_D8: near = simple_to_screen(src, out, count, 4, 0, 3); break;
        case NJD_CV_UF: near = simple_to_screen(src, out, count, 4, 0, 0); break;
        case NJD_CV_VN: near = simple_to_screen(src, out, count, 6, 1, 0); break;
        case NJD_CV_VN_D8: case NJD_CV_VN_UF: case NJD_CV_VN_NF:
            own_cnk_undone++;
            /* fall through */
        default:
            near = count;
            break;
        }
        lit_vertices = kind == NJD_CV_SH + 1 || kind == NJD_CV || kind == NJD_CV_UF || kind == NJD_CV_NF ||
                       kind == NJD_CV_VN || kind == NJD_CV_VN_UF || kind == NJD_CV_VN_NF;
        nj_cnk_near += near;
        if (kind != NJD_CV_VN_NF || (head & 0x7F00) == 0x200)
            nj_cnk_total += count;
        list += size * 2 - 2;
    }
}

/* ---- one light: the strips ---- */

enum { LIT_TEXTURED, OWN_TEXTURED, LIT_TWO_SIDED, LIT_PLAIN };

typedef struct {
    const RD_STATE *state;
    int kind;
    Float uv_scale, ambient;
    Float face[4], shine[4];
} RUN;

typedef struct { const Float *e; Float u, v; } VTX;

/* a corner out: a and b are the two words after its texture place: a lit one's light and highlight, or the two
   colours as they stand */
static void corner(const RUN *r, Float x, Float y, Float z, Float u, Float v, Uint32 a, Uint32 b)
{
    RD_VTX *o = own_cnk_corner();

    o->x = x, o->y = y, o->z = z, o->u = u, o->v = v;
    if (r->kind == OWN_TEXTURED) {
        o->base = a, o->offset = b;
    } else {
        Float lit = float_of(a), shine = float_of(b);
        o->base = pack4(r->face[0], r->face[1] * lit, r->face[2] * lit, r->face[3] * lit);
        o->offset = r->kind == LIT_PLAIN ? 0 : pack4(r->shine[0], r->shine[1] * shine, r->shine[2] * shine, r->shine[3] * shine);
    }
}

/* a strip's vertex out; behind: lit as a face seen from behind (the light's sign turned) */
static void put(const RUN *r, const VTX *v, int behind)
{
    const Float *e = v->e;

    if (r->kind == OWN_TEXTURED) {
        corner(r, e[S_X], e[S_Y], e[S_INV], v->u, v->v, ((const Uint32 *)e)[S_LIGHT], ((const Uint32 *)e)[S_SHINE]);
    } else {
        Float lit = (behind ? -e[S_LIGHT] : e[S_LIGHT]) + r->ambient;
        if (r->ambient > lit)
            lit = r->ambient;
        corner(r, e[S_X], e[S_Y], e[S_INV], v->u, v->v, word_of(lit), word_of(behind ? -e[S_SHINE] : e[S_SHINE]));
    }
}

static void strip_end(const RUN *r) { own_cnk_strip(r->state, 0); }

/* which sides of the screen an entry is past (own_cnk.c's, as these models' cut asks it) */
static int sides(const Float *e)
{
    if (0.0f > e[S_INV])
        return (e[S_X] > 0.0f ? 1 : 2) | (e[S_Y] > 0.0f ? 4 : 8);
    return (0.0f > e[S_X] ? 1 : 0) | (e[S_X] > 640.0f ? 2 : 0) | (0.0f > e[S_Y] ? 4 : 0) | (e[S_Y] > 480.0f ? 8 : 0);
}

/* a triangle that reaches behind depth 1, cut there and drawn as a strip of three or four. turn: the strip's winding
   at this triangle (1 or -1). The triangle's facing is taken in the view, from its corners' places there: the lit
   kinds leave out one facing away, a two-sided one lights it from behind */
static void cut(const RUN *r, const VTX *tri, Float turn)
{
    struct { Float vx, vy, depth, ch[4]; Uint32 word[2]; const Float *e; } in[3], *p, *q;
    struct { Float x, y, z, u, v; Uint32 a, b; } out[4];
    int scaled = r->kind == OWN_TEXTURED || r->kind == LIT_TWO_SIDED;   /* the view's x and y true, not times the screen's scale */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, facing, t;
    Sint32 i, n = 0;

    if (nj_flags & FLAG_NO_NEAR_CLIP)
        return;
    if ((r->kind == LIT_TEXTURED || r->kind == LIT_PLAIN) && (sides(tri[0].e) & sides(tri[1].e) & sides(tri[2].e)))
        return;
    for (i = 0; i < 3; i++) {
        const Float *e = tri[i].e;
        in[i].e = e;
        in[i].depth = e[S_DEPTH];
        in[i].vx = (e[S_X] - cx) * e[S_DEPTH];
        in[i].vy = (e[S_Y] - cy) * e[S_DEPTH];
        if (scaled)
            in[i].vx = in[i].vx * _nj_screen_.ooxad, in[i].vy = in[i].vy * _nj_screen_.ooyad;
        in[i].ch[0] = tri[i].u, in[i].ch[1] = tri[i].v;
    }
    facing = in[2].vy * (in[1].vx * in[0].depth - in[1].depth * in[0].vx);
    facing = fused(in[1].depth * in[0].vy - in[1].vy * in[0].depth, in[2].vx, facing);
    facing = fused(in[1].vy * in[0].vx - in[1].vx * in[0].vy, in[2].depth, facing) * turn;
    if (r->kind == OWN_TEXTURED ? 0.0f > facing : r->kind != LIT_TWO_SIDED && facing > 0.0f)
        return;
    for (i = 0; i < 3; i++) {
        const Float *e = in[i].e;
        if (r->kind == OWN_TEXTURED) {
            in[i].word[0] = ((const Uint32 *)e)[S_LIGHT], in[i].word[1] = ((const Uint32 *)e)[S_SHINE];
        } else if (r->kind == LIT_TWO_SIDED) {
            in[i].ch[2] = facing >= 0.0f ? r->ambient + e[S_LIGHT] : r->ambient - e[S_LIGHT];
            if (in[i].ch[2] < r->ambient)
                in[i].ch[2] = r->ambient;
            in[i].ch[3] = facing >= 0.0f ? e[S_SHINE] : -e[S_SHINE];
        } else {
            in[i].ch[2] = e[S_LIGHT] + r->ambient;
            if (r->ambient > in[i].ch[2])
                in[i].ch[2] = r->ambient;
            in[i].ch[3] = e[S_SHINE];
        }
    }
    p = &in[2];
    for (i = 0; i < 3; p = q, i++) {
        q = &in[i];
        if (!(p->depth > 1.0f) != !(q->depth > 1.0f)) {
            Float vx, vy;
            t = (1.0f + -p->depth) / (q->depth - p->depth);
            vx = fused(t, q->vx - p->vx, p->vx), vy = fused(t, q->vy - p->vy, p->vy);
            out[n].x = scaled ? fused(_nj_screen_.xad, vx, cx) : cx + vx;
            out[n].y = scaled ? fused(_nj_screen_.yad, vy, cy) : cy + vy;
            out[n].z = 1.0f;
            out[n].u = fused(t, q->ch[0] - p->ch[0], p->ch[0]);
            out[n].v = fused(t, q->ch[1] - p->ch[1], p->ch[1]);
            if (r->kind == OWN_TEXTURED) {
                out[n].a = own_cnk_between_colours(t, p->word[0], q->word[0]);
                out[n].b = own_cnk_between_colours(t, p->word[1], q->word[1]);
            } else {
                out[n].a = word_of(fused(t, q->ch[2] - p->ch[2], p->ch[2]));
                out[n].b = word_of(fused(t, q->ch[3] - p->ch[3], p->ch[3]));
            }
            n++;
        }
        if (q->depth > 1.0f) {
            out[n].x = q->e[S_X], out[n].y = q->e[S_Y], out[n].z = q->e[S_INV];
            out[n].u = q->ch[0], out[n].v = q->ch[1];
            out[n].a = r->kind == OWN_TEXTURED ? q->word[0] : word_of(q->ch[2]);
            out[n].b = r->kind == OWN_TEXTURED ? q->word[1] : word_of(q->ch[3]);
            n++;
        }
    }
#define OUT(K) corner(r, out[K].x, out[K].y, out[K].z, out[K].u, out[K].v, out[K].a, out[K].b)
    OUT(0);
    OUT(1);
    if (n != 3)
        OUT(3);
    OUT(2);
#undef OUT
    strip_end(r);
    _nj_draw_polygon_ += n;
}

/* a strip chunk's strips walked as triangles (own_cnk.c's strips_in_front says how a strip lies). One facing the
   viewer goes out, the ones that follow each other out as one strip; a two-sided chunk's facing away go out too, in
   strips of their own, lit from behind. clipped: some vertex of the model is not in front of depth 1, and a
   triangle with one that is not ends the strip and is cut */
static void simple_strips(const RUN *r, const Sint16 *p, Sint32 flags, const Float *vbuf, int clipped)
{
    Sint32 strips = flags & 0x3FFF, skip = (Uint32)flags >> 14 & 3, walked = 0, written = 0;
    int textured = r->kind != LIT_PLAIN;

#define NEXT(V) { \
    (V).e = vbuf + *p++ * S_FLOATS; \
    (V).u = (V).v = 0.0f; \
    if (textured) { (V).u = (Float)p[0] * r->uv_scale; (V).v = (Float)p[1] * r->uv_scale; p += 2; } \
}
    for (; strips > 0; strips--) {
        Sint32 n = *p++, front = 0, back = 0;
        Float turn = nj_flags & FLAG_MIRROR ? -1.0f : 1.0f;
        VTX t[3];

        if (n < 0)
            n = -n, turn = -turn;
        walked += n;
        NEXT(t[0]);
        NEXT(t[1]);
        t[2] = t[1];
        for (n -= 2; n > 0; n--, turn = -turn) {
            const Float *a, *b, *c;
            Float d0, d1, d2, side;
            int near = 0, faces;

            NEXT(t[2]);
            p += skip;
            a = t[0].e, b = t[1].e, c = t[2].e;
            d0 = a[S_DEPTH], d1 = b[S_DEPTH], d2 = c[S_DEPTH];
            if (clipped) {
                /* (the arcade's writers do not all ask "in front" the same way at depth 1 itself) */
                near = r->kind == OWN_TEXTURED ? !(d0 > 1.0f) || !(d1 > 1.0f) || !(d2 > 1.0f)
                                               : 1.0f > d0 || 1.0f > d1 || 1.0f > d2;
            }
            if (near) {
                if (front != 0) {
                    put(r, &t[1], 0);
                    strip_end(r);
                    written += front + 1;
                } else if (back != 0) {
                    put(r, &t[1], 1);
                    strip_end(r);
                    written += back + 1;
                }
                front = back = 0;
                if (r->kind == LIT_TWO_SIDED ? d0 > 1.0f || d1 > 1.0f || !(1.0f > d2) : d0 > 1.0f || d1 > 1.0f || d2 > 1.0f)
                    cut(r, t, turn);
                t[0] = t[1], t[1] = t[2];
                continue;
            }
            /* twice the triangle's area on the screen, signed by its winding (the arcade's writers sum it two ways) */
            if (r->kind == LIT_PLAIN || (r->kind == OWN_TEXTURED && clipped))
                side = ((b[S_X] - a[S_X]) * (c[S_Y] - b[S_Y]) - (b[S_Y] - a[S_Y]) * (c[S_X] - b[S_X])) * turn;
            else
                side = ((c[S_X] - b[S_X]) * (a[S_Y] - b[S_Y]) - (c[S_Y] - b[S_Y]) * (a[S_X] - b[S_X])) * turn;
            faces = 0.0f > side;
            if (faces) {
                if (back != 0) {
                    put(r, &t[1], 1);
                    strip_end(r);
                    written += back + 1, back = 0;
                }
                if (front == 0)
                    put(r, &t[0], 0), front = 1;
                put(r, &t[1], 0), front++;
            } else {
                if (front != 0) {
                    put(r, &t[1], 0);
                    strip_end(r);
                    written += front + 1, front = 0;
                }
                if (r->kind == LIT_TWO_SIDED) {
                    if (back == 0)
                        put(r, &t[0], 1), back = 1;
                    put(r, &t[1], 1), back++;
                }
            }
            t[0] = t[1], t[1] = t[2];
        }
        if (front != 0) {
            put(r, &t[2], 0);
            strip_end(r);
            written += front + 1;
        } else if (back != 0) {
            put(r, &t[2], 1);
            strip_end(r);
            written += back + 1;
        }
    }
#undef NEXT
    _nj_draw_polygon_ += written;
    _nj_calc_polygon_ += walked;
}

/* a strip chunk drawn */
static void simple_chunk(Sint32 head, const Sint16 *p, Sint32 flags, Sint32 near, const Float *vbuf)
{
    Sint32 kind = head & 0xFF, at;
    Uint32 low;
    RUN r;

    if (kind != NJD_CS && kind != NJD_CS_UVN && kind != NJD_CS_UVH)
        return;
    if (nj_flags & FLAG_CONSTANT_ATTR)
        head = (Sint16)(((Uint32)head & _nj_constant_attr_and_) | _nj_constant_attr_or_);
    at = head >> 8;
    _nj_flat_model_flag_ = (at & AT_FLAT) != 0;
    memset(&r, 0, sizeof r);
    r.ambient = at & AT_IGNORE_LIGHT ? 1.0f : at & AT_IGNORE_AMBIENT ? 0.0f : nj_cnk_simple_light.ambient;
    r.uv_scale = kind == NJD_CS_UVN ? 1.0f / 256.0f : 1.0f / 1024.0f;
    r.face[0] = nj_cnk_simple_diffuse[0];
    if (at & AT_ENVIRONMENT) {
        own_cnk_undone++;
        return;
    }
    if (kind != NJD_CS && lit_vertices) {
        /* lit and textured: the texture's colour times the light (of the light's colour, and the material's unless the
           game drops it), plus the highlight in the material's specular */
        int k, no_material = (nj_flags & FLAG_SIMPLE_NO_MATERIAL) != 0;
        for (k = 1; k < 4; k++)
            r.face[k] = (no_material ? 1.0f : nj_cnk_simple_diffuse[k]) * (at & AT_IGNORE_LIGHT ? 1.0f : _nj_lcolor_simple[k]);
        if (!(at & AT_IGNORE_SPECULAR))
            memcpy(r.shine, nj_cnk_simple_specular, sizeof r.shine);
        low = 0x28 | (at & AT_IGNORE_SPECULAR ? 0 : 4) | (at & AT_FLAT ? 0 : 2);
        r.kind = at & AT_DOUBLE_SIDE ? LIT_TWO_SIDED : LIT_TEXTURED;
    } else if (kind != NJD_CS) {
        if (at & AT_DOUBLE_SIDE) {          /* (colours of their own, two-sided: none in the game) */
            own_cnk_undone++;
            return;
        }
        low = 0x08 | (at & AT_FLAT ? 0 : 2);
        r.kind = OWN_TEXTURED;
    } else {
        int k;
        if (!lit_vertices || (at & AT_DOUBLE_SIDE)) {   /* (plain with colours of their own, or two-sided: none) */
            own_cnk_undone++;
            return;
        }
        for (k = 1; k < 4; k++)
            r.face[k] = at & AT_IGNORE_AMBIENT ? nj_cnk_simple_diffuse[k] : nj_cnk_simple_diffuse[k] * _nj_lcolor_simple[k];
        low = 0x20 | (at & AT_FLAT ? 0 : 2);
        r.kind = LIT_PLAIN;
    }
    r.state = own_cnk_state(low, at & AT_USE_ALPHA);
    simple_strips(&r, p, flags, vbuf, near != 0);
}

static void simple_polygons(const Sint16 *p, Sint32 near, const Float *vbuf)
{
    for (;;) {
        Sint32 head = *p, kind = head & 0xFF, size;
        const Sint16 *next;

        if (head == NJD_CE)
            return;
        if (kind == NJD_CB_CP) {
            nj_cnk_cache[head >> 8 & 0xFF] = (Sint16 *)(p + 1);
            nj_cnk_depth++;
            return;
        }
        if (kind == NJD_CB_DP) {
            simple_polygons(nj_cnk_cache[head >> 8 & 0xFF], near, vbuf);
            nj_cnk_depth--;
        }
        next = own_cnk_set_up(p, nj_cnk_simple_diffuse, 0, nj_cnk_simple_specular, 1);
        if (next != 0) {
            p = next;
            continue;
        }
        size = (Uint16)p[1];
        if (near < nj_cnk_total)
            simple_chunk(head, p + 3, p[2], near, vbuf);
        p += 2 + size;
    }
}

Sint32 njCnkSimpleDrawModel(NJS_CNK_MODEL *model)
{
    Float *vbuf = (Float *)_nj_vertex_buf_;

    if ((nj_flags & FLAG_MODEL_CLIP) && model->r > 0.0f && njCnkModelClip(model))
        return -1;
    if (model->vlist != 0)
        simple_vertices((const Sint16 *)model->vlist, vbuf);
    if (model->plist != 0)
        simple_polygons(model->plist, nj_cnk_near, vbuf);
    return 0;
}

void njCnkSimpleDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkSimpleDrawModel);
}

/* ---- the light set ---- */

/* a screen vertex of these, 16 floats: the depth, x, y, 1/depth, an alpha, the lights' three colours; the view's x
   and y; the normal in the view (x, minus y, z); the three colours less one */
enum { M_DEPTH, M_X, M_Y, M_INV, M_ALPHA, M_RED, M_VX = 8, M_NX = 10, M_OVER = 13, M_FLOATS = 16 };

static void multi_vertices(const Sint16 *list, Float *vbuf)
{
    const Float *m = own_matrix_cur();

    for (;;) {
        Sint32 head = *list++, kind, count, near = 0, i;
        Uint32 size;
        const Float *src;
        Float *e, p[4], n[4], c[3], inv;

        if (head == NJD_CE)
            return;
        size = (Uint16)*list++;
        e = vbuf + *list++ * M_FLOATS;
        count = *list++;
        src = (const Float *)list;
        if (!(head & 0x8000))
            nj_cnk_near = nj_cnk_total = 0;
        head &= ~0x8000;
        kind = head & 0xFF;
        _nj_calc_vertex_ += count;
        if (kind == NJD_CV_VN) {
            for (i = 0; i < count; i++, src += 6, e += M_FLOATS) {
                own_cnk_through(m, src, 1.0f, p);
                own_cnk_through(m, src + 3, 0.0f, n);
                n[3] = 0.0f;
                own_cnk_lights(nj_mat_b, p, n, c);
                e[M_DEPTH] = -p[2], inv = 1.0f / e[M_DEPTH];
                if (1.0f > e[M_DEPTH])
                    near++;
                e[M_X] = fused(inv, _nj_screen_.xad * p[0], _nj_screen_.cx);
                e[M_Y] = fused(inv, _nj_screen_.yad * p[1], _nj_screen_.cy);
                e[M_INV] = inv;
                e[M_ALPHA] = nj_cnk_dq.on ? own_cnk_fade(e[M_DEPTH]) : 1.0f;
                e[M_RED] = c[0], e[M_RED + 1] = c[1], e[M_RED + 2] = c[2];
                e[M_VX] = p[0], e[M_VX + 1] = p[1];
                e[M_NX] = n[0], e[M_NX + 1] = -n[1], e[M_NX + 2] = n[2];
                e[M_OVER] = c[0] - 1.0f, e[M_OVER + 1] = c[1] - 1.0f, e[M_OVER + 2] = c[2] - 1.0f;
            }
        } else {
            if (kind == NJD_CV_VN_D8 || kind == NJD_CV_VN_NF)
                own_cnk_undone++;
            near = count;
        }
        nj_cnk_near += near;
        if (kind != NJD_CV_VN_NF || (head & 0xFF00) == 0x200)
            nj_cnk_total += count;
        list += size * 2 - 2;
    }
}

/* a strip chunk: textured strips, or plain ones wrapped in the environment's picture (its place on a vertex from
   the vertex's normal), the facing triangles */
static void multi_chunk(Sint32 head, const Sint16 *p, Sint32 flags, Sint32 near, const Float *vbuf)
{
    Sint32 kind = head & 0xFF, at, strips = flags & 0x3FFF, skip = (Uint32)flags >> 14 & 3, walked = 0, written = 0, k;
    const Float *ambient = (const Float *)nj_mat_b + 21;
    const RD_STATE *state;
    Float mul[4], add[3], uv_scale = kind == NJD_CS_UVN ? 1.0f / 256.0f : 1.0f / 1024.0f, su = 0.5f, sv = 0.5f;
    int wrapped;

    if (kind != NJD_CS && kind != NJD_CS_UVN && kind != NJD_CS_UVH)
        return;
    at = (Uint16)head;
    if (nj_flags & FLAG_CONSTANT_ATTR)
        at = (Uint16)((at & _nj_constant_attr_and_) | _nj_constant_attr_or_);
    at = at >> 8 & 0xFF;
    if (nj_cnk_dq.on)
        at |= AT_USE_ALPHA;
    _nj_flat_model_flag_ = (at & AT_FLAT) != 0;
    wrapped = (at & AT_ENVIRONMENT) != 0;
    /* what the game's models are: not clipped, with the material, and plain only when wrapped */
    if (near != 0 || (nj_flags & FLAG_SIMPLE_NO_MATERIAL) || (kind == NJD_CS) != wrapped) {
        own_cnk_undone++;
        return;
    }
    for (k = 0; k < 4; k++)
        mul[k] = nj_cnk_simple_multi_diffuse[k];
    for (k = 0; k < 3; k++)
        add[k] = at & AT_IGNORE_AMBIENT ? 0.0f : nj_cnk_simple_multi_ambient[1 + k] * ambient[k];
    if (nj_flags & FLAG_UV_SCROLL)
        su = _nj_uv_scroll_u_ + 0.5f, sv = _nj_uv_scroll_v_ + 0.5f;
    state = own_cnk_state(0x18 | (at & AT_IGNORE_SPECULAR ? 0 : 4) | (at & AT_FLAT ? 0 : 2), at & AT_USE_ALPHA);

#define NEXT(V) { \
    (V).e = vbuf + *p++ * M_FLOATS; \
    if (wrapped) { (V).u = fused(0.5f, (V).e[M_NX], su); (V).v = fused(0.5f, (V).e[M_NX + 1], sv); } \
    else { (V).u = (Float)p[0] * uv_scale; (V).v = (Float)p[1] * uv_scale; p += 2; } \
}
#define PUT(V) { \
    RD_VTX *o_ = own_cnk_corner(); \
    const Float *e_ = (V).e; \
    o_->x = e_[M_X], o_->y = e_[M_Y], o_->z = e_[M_INV], o_->u = (V).u, o_->v = (V).v; \
    if (wrapped) \
        o_->base = pack4(e_[M_ALPHA] * mul[0], e_[M_RED] * mul[1] + add[0], e_[M_RED + 1] * mul[2] + add[1], \
                         e_[M_RED + 2] * mul[3] + add[2]); \
    else \
        o_->base = pack4(e_[M_ALPHA] * mul[0], fused(e_[M_RED], mul[1], add[0]), fused(e_[M_RED + 1], mul[2], add[1]), \
                         fused(e_[M_RED + 2], mul[3], add[2])); \
    o_->offset = pack4(0.0f, e_[M_OVER], e_[M_OVER + 1], e_[M_OVER + 2]); \
}
    for (; strips > 0; strips--) {
        Sint32 n = *p++, out = 0;
        Float turn = nj_flags & FLAG_MIRROR ? -1.0f : 1.0f;
        VTX t[3];

        if (n < 0)
            n = -n, turn = -turn;
        walked += n;
        NEXT(t[0]);
        NEXT(t[1]);
        t[2] = t[1];
        for (n -= 2; n > 0; n--, turn = -turn) {
            const Float *a, *b, *c;

            NEXT(t[2]);
            p += skip;
            a = t[0].e, b = t[1].e, c = t[2].e;
            if (0.0f > ((b[M_X] - a[M_X]) * (c[M_Y] - b[M_Y]) - (b[M_Y] - a[M_Y]) * (c[M_X] - b[M_X])) * turn) {
                if (out == 0) {
                    PUT(t[0]);
                    out = 1;
                }
                PUT(t[1]);
                out++;
            } else if (out != 0) {
                PUT(t[1]);
                own_cnk_strip(state, 0);
                written += out + 1, out = 0;
            }
            t[0] = t[1], t[1] = t[2];
        }
        if (out != 0) {
            PUT(t[2]);
            own_cnk_strip(state, 0);
            written += out + 1;
        }
    }
#undef NEXT
#undef PUT
    _nj_draw_polygon_ += written;
    _nj_calc_polygon_ += walked;
}

static void multi_polygons(const Sint16 *p, Sint32 near, const Float *vbuf)
{
    for (;;) {
        Sint32 head = *p, kind = head & 0xFF, size;
        const Sint16 *next;

        if (head == NJD_CE)
            return;
        if (kind == NJD_CB_CP) {
            nj_cnk_cache[head >> 8 & 0xFF] = (Sint16 *)(p + 1);
            nj_cnk_depth++;
            return;
        }
        if (kind == NJD_CB_DP) {
            multi_polygons(nj_cnk_cache[head >> 8 & 0xFF], near, vbuf);
            nj_cnk_depth--;
        }
        next = own_cnk_set_up(p, nj_cnk_simple_multi_diffuse, nj_cnk_simple_multi_ambient, 0, 0);
        if (next != 0) {
            p = next;
            continue;
        }
        size = (Uint16)p[1];
        if (near < nj_cnk_total)
            multi_chunk(head, p + 3, p[2], near, vbuf);
        p += 2 + size;
    }
}

Sint32 njCnkSimpleMultiDrawModel(NJS_CNK_MODEL *model)
{
    Float *vbuf = (Float *)_nj_vertex_buf_;

    if ((nj_flags & FLAG_MODEL_CLIP) && model->r > 0.0f && njCnkModelClip(model))
        return -1;
    nj_cnk_dq.on = 0;
    if (nj_flags & FLAG_DEPTH_QUEUE) {
        NJS_POINT3 c;
        njCalcPoint(0, &model->center, &c);
        if (nj_cnk_dq.near_z < c.z + model->r)
            nj_cnk_dq.on = 1;
    }
    if (model->vlist != 0)
        multi_vertices((const Sint16 *)model->vlist, vbuf);
    if (model->plist != 0)
        multi_polygons(model->plist, nj_cnk_near, vbuf);
    return 0;
}

void njCnkSimpleMultiDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkSimpleMultiDrawModel);
}

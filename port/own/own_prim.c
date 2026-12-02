/* own_prim.c: the polygons, textured strips and lines the game draws by hand, the port's own (OWNLIB_PLAN.md), in
   place of match/src/nj_draw2d.c, nj_draw3d.c, nj_draw_line.c, nj_calc_line.c, nj_cnk_tex3d.c and nj_cnk_texclip.c:

     njDrawPolygon2DExStart/SetData/End, njDrawTexture2DExStart/SetData/End   strips already at screen places
     njDrawPolygon                                                            one such strip, plain
     njDrawTexture3DExStart/SetData/End, njDrawTexture3DEx                    textured strips through the matrix
     njDrawLineExStart/End, njDrawLine2DExSetStrip, njDrawLine3DExSetStrip    lines of a width, each a quad

   A run is begun (Start: opaque or translucent, the state), given strips (SetData), and ended. Each strip goes
   straight to the renderer (own_out.h); nothing is written for the PowerVR. The bullets, the sparks, the words and
   the gauges come this way: several hundred strips a frame.

   None of it is read back by the game, so the maths is the host's: a product-sum in double rounded once where the
   decompiled files' plain route made it so (the pictures are compared pixel for pixel with theirs:
   port/tools/own_game_check.sh). */
#include "sdk.h"
#include <math.h>
#include <string.h>
#include "nj_draw2d.h"
#include "own.h"
#include "own_out.h"

extern NJS_SCREEN _nj_screen_;
extern NJS_CLIP _nj_clip_;

#define FLAG_SHADOW         0x400
#define FLAG_SHADOW_OPAQUE  0x1000

static Float float_of(Uint32 u) { Float f; memcpy(&f, &u, 4); return f; }
static Float fused(Float a, Float b, Float c) { return (Float)((double)a * (double)b + (double)c); }

/* ---- a run's state ---- */

/* what kind of polygon the library's control word is to say (the PowerVR's bits: 2 gouraud, 8 textured), and with
   it whether it is opaque, or seen through (the translucent list, and the vertex's alpha used) */
#define KIND_PLAIN      0x00000002
#define KIND_TEXTURED   0x0000000A
#define KIND_LINE       0x00000000
#define OPAQUE          0x00080000
#define SEEN_THROUGH    0x02100000

static const RD_STATE *run_state;
static Uint32 line_colour;
static Float line_half;

/* the kind into the library's draw state (the control word and the alpha bit), as its own routine does it; the
   shadow flags of the mode set the control word's shadow bit */
static void set_kind(Uint32 kind)
{
    Uint32 keep = nj_param[0] & 0xFDFFFF00;

    if (!(nj_flags & FLAG_SHADOW) && (!(nj_flags & FLAG_SHADOW_OPAQUE) || (kind & SEEN_THROUGH)))
        nj_param[0] = keep | (kind & 0x0200007F);
    else
        nj_param[0] = keep | (kind & 0x020000FF) | 0x80;
    nj_param[2] = (nj_param[2] & 0xFFEFFFFF) | (kind & 0x00100000);
    nj_param[6] = kind;
}

/* a run begun: its state from the library's four words, as an opaque or a translucent polygon carries them */
static void begin(Uint32 kind, int seen_through)
{
    set_kind(kind | (seen_through ? SEEN_THROUGH : OPAQUE));
    run_state = ika_ta_own_state(nj_param[0], nj_param[1],
                                 seen_through ? nj_param[2] : (nj_param[2] & 0x03EFFFFF) | 0x20000000, nj_param[3]);
}

#define STRIP_MOST 1024
static RD_VTX strip[STRIP_MOST];
static int strip_n;

static void corner(Float x, Float y, Float z, Float u, Float v, Uint32 colour)
{
    RD_VTX *o;

    if (strip_n == STRIP_MOST)
        return;
    o = &strip[strip_n++];
    o->x = x, o->y = y, o->z = z, o->u = u, o->v = v, o->base = colour, o->offset = 0;
}

static void strip_end(void)
{
    ika_ta_own_strip(run_state, strip, strip_n, 0);
    strip_n = 0;
}

/* ---- strips at screen places ---- */

void njDrawTexture2DExStart(Int trans) { begin(KIND_TEXTURED, trans != 0); }
void njDrawTexture2DExEnd(void) { }

/* count vertices of x, y, 1/w, u, v and a colour */
void njDrawTexture2DExSetData(NJS_TEXTURE_VTX *p, Int count)
{
    const Float *f = (const Float *)p;
    Sint32 i;

    for (i = 0; i < count; i++, f += 6)
        corner(f[0], f[1], f[2], f[3], f[4], ((const Uint32 *)f)[5]);
    strip_end();
}

void njDrawPolygon2DExStart(Int trans) { begin(KIND_PLAIN, trans != 0); }
void njDrawPolygon2DExEnd(void) { }

/* count vertices of x, y, 1/w and a colour */
void njDrawPolygon2DExSetData(NJS_POLYGON_VTX *p, Int count)
{
    const Float *f = (const Float *)p;
    Sint32 i;

    for (i = 0; i < count; i++, f += 4)
        corner(f[0], f[1], f[2], 0.0f, 0.0f, ((const Uint32 *)f)[3]);
    strip_end();
}

void njDrawPolygon(NJS_POLYGON_VTX *polygon, Int count, Int trans)
{
    begin(KIND_PLAIN, trans != 0);
    njDrawPolygon2DExSetData(polygon, count);
}

void njDrawPolygon3DExEnd(void) { }

/* ---- textured strips through the matrix ---- */

/* a vertex on the screen, or in the view when it has to be cut */
typedef struct { Float x, y, z, u, v; Uint32 colour; } SV;

static SV made[STRIP_MOST];

/* (x, y, z, 1) through the current matrix, each sum in double and rounded once */
static void to_view(const Float *m, const Float *p, Float *out)
{
    Sint32 k;

    for (k = 0; k < 4; k++)
        out[k] = (Float)((double)p[0] * m[k] + (double)p[1] * m[4 + k] + (double)p[2] * m[8 + k] + (double)m[12 + k]);
}

/* count vertices (x y z u v colour) onto the screen, into made. -1: one is past the far clip (the strip is not
   drawn); 1: one is not in front of the near clip (the strip has to be cut); else 0 */
static Sint32 strip_to_screen(const Float *src, Sint32 count)
{
    const Float *m = own_matrix_cur();
    Sint32 cut = 0, i;

    if (count > STRIP_MOST)
        count = STRIP_MOST;
    for (i = 0; i < count; i++, src += 6) {
        Float v[4], depth, inv;

        to_view(m, src, v);
        depth = -v[2], inv = v[3] / depth;
        if (depth > _nj_clip_.f_clip)
            return -1;
        made[i].x = v[0] * _nj_screen_.xad * inv + _nj_screen_.cx;
        made[i].y = v[1] * _nj_screen_.yad * inv + _nj_screen_.cy;
        made[i].z = inv;
        made[i].u = src[3], made[i].v = src[4], made[i].colour = ((const Uint32 *)src)[5];
        if (!(depth > _nj_clip_.n_clip))
            cut = 1;
    }
    return cut;
}

static void put(const SV *s) { corner(s->x, s->y, s->z, s->u, s->v, s->colour); }

static Uint32 between_colours(Float t, Uint32 p, Uint32 q)
{
    Uint32 out = 0;
    Sint32 k;

    for (k = 24; k >= 0; k -= 8) {
        Float from = (Float)(Sint32)(p >> k & 0xFF), to = (Float)(Sint32)(q >> k & 0xFF);
        out |= (Uint32)(Sint32)fused(t, to - from, from) << k;
    }
    return out;
}

/* a triangle that reaches behind the near clip, cut there in the view: what is in front is drawn, a strip of three
   or four */
static void cut_at_near(const SV *a, const SV *b, const SV *c)
{
    const SV *tri[3];
    struct { Float x, y, depth; const SV *s; } in[4], *p, *q;
    SV out[4];
    Float near = _nj_clip_.n_clip, inv = 1.0f / near;
    Float xs = _nj_screen_.xad * inv, ys = _nj_screen_.yad * inv, t;
    Sint32 i, n = 0;

    tri[0] = a, tri[1] = b, tri[2] = c;
    for (i = 0; i < 3; i++) {
        in[i].s = tri[i];
        in[i].depth = 1.0f / tri[i]->z;
        in[i].x = (tri[i]->x - _nj_screen_.cx) * in[i].depth * _nj_screen_.ooxad;
        in[i].y = (tri[i]->y - _nj_screen_.cy) * in[i].depth * _nj_screen_.ooyad;
    }
    in[3] = in[0];
    for (i = 1; i < 4; i++) {
        p = &in[i - 1], q = &in[i];
        if ((p->depth > near) != (q->depth > near)) {
            SV *o = &out[n++];
            t = (near - p->depth) / (q->depth - p->depth);
            o->x = fused(fused(t, q->x - p->x, p->x), xs, _nj_screen_.cx);
            o->y = fused(fused(t, q->y - p->y, p->y), ys, _nj_screen_.cy);
            o->z = inv;
            o->u = fused(t, q->s->u - p->s->u, p->s->u);
            o->v = fused(t, q->s->v - p->s->v, p->s->v);
            o->colour = between_colours(t, p->s->colour, q->s->colour);
        }
        if (q->depth > near)
            out[n++] = *q->s;
    }
    put(&out[0]);
    put(&out[1]);
    if (n != 3)
        put(&out[3]);
    put(&out[2]);
    strip_end();
}

/* the strip in made, some of it not in front of the near clip: its triangles wholly in front as they come, the
   others cut */
static void strip_cut(Sint32 count)
{
    Float limit = 1.0f / _nj_clip_.n_clip;
    Sint32 i, out = 0;

#define IN_FRONT(S) ((S).z > 0.0f && limit > (S).z)
    for (i = 2; i < count; i++) {
        const SV *a = &made[i - 2], *b = &made[i - 1], *c = &made[i];
        if (IN_FRONT(*a) && IN_FRONT(*b) && IN_FRONT(*c)) {
            if (!out)
                put(a);
            put(b);
            out = 1;
        } else {
            if (out) {
                put(b);
                strip_end();
                out = 0;
            }
            if (IN_FRONT(*a) || IN_FRONT(*b) || IN_FRONT(*c))
                cut_at_near(a, b, c);
        }
    }
#undef IN_FRONT
    if (out) {
        put(&made[count < 3 ? 2 : count - 1]);
        strip_end();
    }
}

static void strip_made(Sint32 count, Sint32 cut)
{
    Sint32 i;

    if (cut) {
        strip_cut(count);
        return;
    }
    if (count > STRIP_MOST)
        count = STRIP_MOST;
    for (i = 0; i < count; i++)
        put(&made[i]);
    strip_end();
}

void njDrawTexture3DExStart(Int trans) { begin(KIND_TEXTURED, trans == 1); }
void njDrawTexture3DExEnd(void) { }

void njDrawTexture3DExSetData(NJS_TEXTURE_VTX *p, Int count)
{
    Sint32 cut = strip_to_screen((const Float *)p, count);

    if (cut >= 0)
        strip_made(count, cut);
}

void njDrawTexture3DEx(NJS_TEXTURE_VTX *p, Int n, Int trans)
{
    Sint32 cut = strip_to_screen((const Float *)p, n);

    if (cut < 0)
        return;
    begin(KIND_TEXTURED, trans != 0);
    strip_made(n, cut);
}

/* ---- lines ---- */

/* a run of lines of one colour and width; the lines are drawn as the PowerVR's sprites: flat quads */
void njDrawLineExStart(Float r, Uint32 BaseColor, Sint32 Trans)
{
    Uint32 pcw, tsp;

    set_kind(KIND_LINE | (Trans ? SEEN_THROUGH : OPAQUE));
    pcw = (nj_param[0] & 0x00030000) | (Trans ? 0xA2800000 : 0xA0800000) | (nj_flags & FLAG_SHADOW ? 0x80 : 0);
    tsp = Trans ? (nj_param[2] & 0xFFF7FFFF) | 0x00100000 : (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    run_state = ika_ta_own_state(pcw, nj_param[1], tsp, nj_param[3]);
    line_colour = BaseColor;
    line_half = r;
}

void njDrawLineExEnd(void) { }

/* the segment from (x0, y0) to (x1, y1), 1/w z0 and z1 at its ends, as a quad: (px, py) is half the width across
   it */
static void segment(Float x0, Float y0, Float z0, Float x1, Float y1, Float z1, Float px, Float py)
{
    RD_VTX q[4];
    Sint32 i;

    memset(q, 0, sizeof q);
    q[0].x = x0 + py, q[0].y = y0 - px, q[0].z = z0;
    q[1].x = x1 + py, q[1].y = y1 - px, q[1].z = z1;
    q[2].x = x1 - py, q[2].y = y1 + px, q[2].z = z1;
    q[3].x = x0 - py, q[3].y = y0 + px, q[3].z = q[0].z + q[2].z - q[1].z;
    for (i = 0; i < 4; i++)
        q[i].base = line_colour;
    ika_ta_own_quad(run_state, q);
}

/* Count points on the screen, joined; ooz: their 1/w */
void njDrawLine2DExSetStrip(NJS_POINT2 *vtx, Float ooz, Sint32 Count)
{
    const Float *f = (const Float *)vtx;
    Sint32 i;

    for (i = 1; i < Count; i++, f += 2) {
        Float dx = f[2] - f[0], dy = f[3] - f[1];
        Float inv = 1.0f / sqrtf(dx * dx + dy * dy);
        segment(f[0], f[1], ooz, f[2], f[3], ooz, dx * line_half * inv, dy * line_half * inv);
    }
}

/* a point of a line in the view's terms: the screen's x and y, its depth and 1/depth */
typedef struct { Float x, y, depth, inv; } LP;

static void segment_whole(const LP *a, const LP *b)
{
    Float dx = b->x - a->x, dy = b->y - a->y;
    Float inv = 1.0f / sqrtf(dy * dy + dx * dx);

    segment(a->x, a->y, a->inv, b->x, b->y, b->inv, dx * inv * line_half, dy * inv * line_half);
}

/* a segment with one end behind depth 1: that end moved to where the segment meets it */
static void segment_cut(const LP *a, const LP *b)
{
    Float wa = a->inv, wb = b->inv, t;
    Float xa = (a->x - _nj_screen_.cx) * a->depth * _nj_screen_.ooxad;
    Float ya = (a->y - _nj_screen_.cy) * a->depth * _nj_screen_.ooyad;
    Float yb = (b->y - _nj_screen_.cy) * b->depth * _nj_screen_.ooyad;
    Float xb = (b->x - _nj_screen_.cx) * b->depth * _nj_screen_.ooxad;
    Float sx0, sy0, sx1, sy1, dx, dy, inv;

    if (1.0f < a->depth) {
        wb = 1.0f;
        t = (1.0f - b->depth) / (a->depth - b->depth);
        xb = t * (xa - xb) + xb;
        yb = t * (ya - yb) + yb;
    } else {
        t = (1.0f - a->depth) / (b->depth - a->depth);
        xa = t * (xb - xa) + xa;
        ya = t * (yb - ya) + ya;
        wa = 1.0f;
    }
    sx0 = _nj_screen_.xad * (xa * wa) + _nj_screen_.cx;
    sy0 = _nj_screen_.yad * (ya * wa) + _nj_screen_.cy;
    sx1 = _nj_screen_.xad * (xb * wb) + _nj_screen_.cx;
    sy1 = _nj_screen_.yad * (yb * wb) + _nj_screen_.cy;
    dx = sx1 - sx0, dy = sy1 - sy0;
    inv = 1.0f / sqrtf(dx * dx + dy * dy);
    segment(sx0, sy0, wa, sx1, sy1, wb, line_half * dx * inv, line_half * dy * inv);
}

/* Count points through the matrix, joined: all of the strip when every point is in front of depth 1, none of it
   when none is, else segment by segment, the ones that cross cut */
void njDrawLine3DExSetStrip(NJS_POINT3 *vtx, Sint32 Count)
{
    static LP pt[STRIP_MOST];
    const Float *m = own_matrix_cur(), *f = (const Float *)vtx;
    Sint32 behind = 0, i;

    if (Count > STRIP_MOST)
        Count = STRIP_MOST;
    for (i = 0; i < Count; i++, f += 3) {
        Float v[4];

        to_view(m, f, v);
        pt[i].depth = -v[2], pt[i].inv = v[3] / pt[i].depth;
        pt[i].x = v[0] * _nj_screen_.xad * pt[i].inv + _nj_screen_.cx;
        pt[i].y = v[1] * _nj_screen_.yad * pt[i].inv + _nj_screen_.cy;
        if (!(pt[i].depth > v[3]))
            behind++;
    }
    if (behind == Count)
        return;
    for (i = 1; i < Count; i++) {
        const LP *a = &pt[i - 1], *b = &pt[i];
        int a_behind = 1.0f > a->depth, b_behind = 1.0f > b->depth;

        if (behind == 0 || (!a_behind && !b_behind))
            segment_whole(a, b);
        else if (a_behind != b_behind)
            segment_cut(a, b);
    }
}

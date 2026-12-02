/* own_cnk.c: chunk models drawn, the port's own (OWNLIB_PLAN.md): the calls njCnkEasyDrawModel, njCnkEasyDrawObject
   and njCnkModelClip, and the walk of an object tree every model draw shares (njCnkTransformObject), in place of
   match/src/nj_cnk_object.c, nj_cnk_clip.c, nj_cnk_plist.c, nj_cnk_vlist.c, nj_cnk_vertex.c, nj_cnk_strip.c,
   nj_cnk_easyclip.c, nj_cnk_nearclip.c and nj_cnk_easy_vnnf.c.

   A chunk model (the SDK's public format, NjChunk.h) is two lists of 16-bit words. The vertex list's chunks give
   vertices a place each in a buffer the game set aside (16 bytes a place); the polygon list's chunks set a blend, a
   texture, a material, and give strips of those places. Drawing a model is two steps:

     1. every vertex through the current matrix to the screen: x, y, 1/depth, and a fourth word: 1.0, its own colour,
        or how the "Easy" light falls on it (one direction, an ambient floor);
     2. every strip chunk's triangles to the renderer (own_out.h), under the state its head and the chunks before it
        make. A triangle facing away or wholly off the screen is left out here; one that reaches behind the viewer is
        cut at depth 1.

   Nothing here is read back by the game's logic (but njCnkModelClip's answer, kept as the arcade makes it unless the
   port draws with its own maths), so the maths is the host's plain single precision, NEON on the MiSTer: the same
   sums the port's fast routes in the decompiled files made, so the two builds draw the same pixels
   (port/tools/own_game_check.sh with IKA_DRAW_EXACT=0 IKA_DRAW_CULL=1).

   Still the decompiled library's, read and written here as it keeps them: the four PowerVR words of the draw state
   (nj_param: the texture and blend routines and the 2D routines share them), the mode flags, the screen and clip, the
   Easy light, the constant material and attributes. */
#include "sdk.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sh4_fpu_host.h>
#include "nj_draw2d.h"
#include "own.h"
#include "own_out.h"
#include "own_cnk.h"
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <easy_vtx_neon.h>
#endif

/* ---- the library's state this file reads ---- */
typedef struct { Float x, y, z, neg_inten, ambient; } EASY_LIGHT;
extern EASY_LIGHT nj_cnk_easy_light;        /* the light's direction, minus its strength, the ambient floor */
extern Float _nj_lcolor_easy[4];            /* the light's colour (a r g b; a is the material's alpha) */
extern NJS_SCREEN _nj_screen_;
extern NJS_CLIP _nj_clip_;
extern void *_nj_vertex_buf_;
extern Int _nj_calc_vertex_, _nj_calc_polygon_, _nj_draw_polygon_;
extern Uint32 _nj_constant_attr_and_, _nj_constant_attr_or_, _nj_flat_model_flag_;
extern NJS_ARGB _nj_constant_material_;
extern Float nj_tiny;                       /* a weight's unit */
extern int ika_draw_plain __attribute__((weak));
extern Uint32 rd_gl1_cull_bits __attribute__((weak));  /* the back end's least doubled area of a triangle it draws */

/* what the decompiled files still in the build share with this one */
Uint32 nj_cnk_blend_override;          /* the blend that stands for every chunk's own, when the mode flags ask */
Sint32 nj_cnk_near, nj_cnk_total;           /* a model's vertices not in front of depth 1, and all of them */
Sint32 nj_cnk_depth;
Sint16 *nj_cnk_cache[256];                  /* polygon lists kept by a cache chunk for a later model */
Uint32 nj_cnk_vtype;
Float nj_cnk_easy_diffuse[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
Float nj_cnk_easy_specular[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
NJS_MATRIX nj_cnk_matrix;                   /* the matrix an object kept for a later one's rotation */
int cnk_easy_both;
unsigned cnk_easy_count[4], cnk_easy_tris[2];      /* for the run's last lines (host/lib.c) */


/* ---- the object tree ---- */

/* the current matrix's turn (its first three columns' first three rows) made m's */
void njCnkSetRotate(NJS_MATRIX *m)
{
    Float now[16];
    const Float *from = (const Float *)m;
    Sint32 c, r;

    njGetMatrix((NJS_MATRIX *)now);
    for (c = 0; c < 3; c++)
        for (r = 0; r < 3; r++)
            now[4 * c + r] = from[4 * c + r];
    njSetMatrix(0, (NJS_MATRIX *)now);
}

/* an object and its siblings: each one's place, turn and size onto the matrix, its model drawn by draw, its children
   under the same matrix */
void njCnkTransformObject(NJS_CNK_OBJECT *obj, Sint32 (*draw)(NJS_CNK_MODEL *))
{
    for (; obj != 0; obj = obj->sibling) {
        Uint32 f = obj->evalflags;
        Sint32 moves = (f & (NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL)) !=
                       (NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL);
        Sint32 drawn = 0;

        if (f & NJD_EVAL_ROTATE_BASE)
            njGetMatrix(&nj_cnk_matrix);
        if (moves) {
            njPushMatrixEx();
            if (!(f & NJD_EVAL_UNIT_POS))
                njTranslateEx((NJS_VECTOR *)obj->pos);
            if (!(f & NJD_EVAL_UNIT_ANG)) {
                if (f & NJD_EVAL_ROTATE_SET)
                    njCnkSetRotate(&nj_cnk_matrix);
                else if (f & NJD_EVAL_QUATERNION)
                    njQuaternionEx2(obj->re_quat, (Float *)obj->ang);
                else
                    njRotateEx(obj->ang, f & NJD_EVAL_ZXY_ANG);
            }
            if (!(f & NJD_EVAL_UNIT_SCL))
                njScaleEx((NJS_VECTOR *)obj->scl);
        }
        if (!(f & NJD_EVAL_HIDE))
            drawn = draw(obj->model);
        if (!(f & NJD_EVAL_BREAK) && (!(f & NJD_EVAL_CLIP) || drawn == 0))
            njCnkTransformObject(obj->child, draw);
        if (moves)
            njPopMatrixEx();
    }
}

/* ---- a model's sphere against the view ---- */

/* 1 when none of the sphere can show: wholly past the far clip, behind the near one, or past a side of the clip's
   window at its nearest depth */
Sint32 njCnkModelClip(NJS_CNK_MODEL *model)
{
    const Float *m = own_matrix_cur();
    Float c[4], r = model->r, depth, reach, x, y, rx, ry;

    c[0] = model->center.x, c[1] = model->center.y, c[2] = model->center.z, c[3] = 1.0f;
    if (&ika_draw_plain != 0 && ika_draw_plain) {
        Float px = c[0], py = c[1], pz = c[2];
        c[0] = m[0] * px + m[4] * py + m[8] * pz + m[12];
        c[1] = m[1] * px + m[5] * py + m[9] * pz + m[13];
        c[2] = m[2] * px + m[6] * py + m[10] * pz + m[14];
    } else {
        ika_ftrv(m, c, c);
    }
    depth = -c[2];
    if (depth > _nj_clip_.f_clip + r)
        return 1;
    reach = depth + r;
    if (!(reach > _nj_clip_.n_clip))
        return 1;
    x = c[0] * _nj_screen_.xad, rx = r * _nj_screen_.xad;
    y = c[1] * _nj_screen_.yad, ry = r * _nj_screen_.yad;
    if (x - rx > _nj_clip_.x1 * reach || _nj_clip_.x0 * reach > x + rx)
        return 1;
    if (y + ry > _nj_clip_.y1 * reach || _nj_clip_.y0 * reach > y - ry)
        return 1;
    return 0;
}

/* ---- step 1: the vertices ---- */

/* a vertex's fourth word */
enum { W_ONE, W_OWN, W_LIT };

/* the Easy light as the model's vertices meet it: its direction through the matrix's turn, backwards (so a normal
   dotted with it is the light falling on it), times its strength; d[3] the ambient floor */
static void light_for_model(const Float *m, Float *d)
{
    Float l[4];

    l[0] = nj_cnk_easy_light.x, l[1] = nj_cnk_easy_light.y, l[2] = nj_cnk_easy_light.z, l[3] = 0.0f;
    d[0] = dot4(l, m) * nj_cnk_easy_light.neg_inten;
    d[1] = dot4(l, m + 4) * nj_cnk_easy_light.neg_inten;
    d[2] = dot4(l, m + 8) * nj_cnk_easy_light.neg_inten;
    d[3] = nj_cnk_easy_light.ambient;
}

/* n vertices of stride floats (x y z first; a normal at 3 for a lit one; its own word at own) to out. Returns how
   many are not in front of depth 1 */
static Sint32 to_screen(const Float *src, Float *out, Sint32 n, int stride, int kind, int own)
{
    const Float *m = own_matrix_cur();
    Float xad = _nj_screen_.xad, yad = _nj_screen_.yad, cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Float d[4];
    Sint32 near = 0;

    d[0] = d[1] = d[2] = d[3] = 0.0f;
    if (kind == W_LIT)
        light_for_model(m, d);
    {
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
        EASY_XF xf;
        float32x4_t dv = vld1q_f32(d);

        easy_xf_set(&xf, m, xad, yad, cx, cy);
        /* four at once where the vertex's floats fall into vectors as they lie */
        if (stride == 4 && (kind == W_ONE || (kind == W_OWN && own == 3))) {
            float32x4_t one = vdupq_n_f32(1.0f);
            for (; n >= 4; n -= 4, src += 16, out += 16) {
                float32x4x4_t s = vld4q_f32(src);
                vst4q_f32(out, easy_xf_four(&xf, s.val[0], s.val[1], s.val[2], kind == W_OWN ? s.val[3] : one));
            }
        } else if (stride == 3 && kind == W_ONE) {
            float32x4_t one = vdupq_n_f32(1.0f);
            for (; n >= 4; n -= 4, src += 12, out += 16) {
                float32x4x3_t s = vld3q_f32(src);
                vst4q_f32(out, easy_xf_four(&xf, s.val[0], s.val[1], s.val[2], one));
            }
        }
        for (; n > 0; n--, src += stride, out += 4) {
            vst1q_f32(out, easy_xf_vertex(&xf, src));
            if (kind == W_LIT)
                vst1_lane_f32(out + 3, easy_xf_light(dv, src + 3), 0);
            else
                ((Uint32 *)out)[3] = kind == W_OWN ? ((const Uint32 *)src)[own] : 0x3F800000;
        }
        near = easy_xf_near(&xf);
#else
        /* the matrix with the screen's scale in its rows, so a vertex is three sums, a divide and the centre */
        Float s[16];
        int k;

        for (k = 0; k < 16; k++)
            s[k] = m[k] * ((k & 3) == 0 ? xad : (k & 3) == 1 ? yad : (k & 3) == 2 ? -1.0f : 1.0f);
        for (; n > 0; n--, src += stride, out += 4) {
            Float x = src[0], y = src[1], z = src[2];
            Float depth = x * s[2] + y * s[6] + z * s[10] + s[14], inv = 1.0f / depth;

            out[0] = (x * s[0] + y * s[4] + z * s[8] + s[12]) * inv + cx;
            out[1] = (x * s[1] + y * s[5] + z * s[9] + s[13]) * inv + cy;
            out[2] = inv;
            if (!(depth > 1.0f))
                near++;
            if (kind == W_LIT) {
                Float lit = d[0] * src[3] + d[1] * src[4] + d[2] * src[5] + d[3];
                out[3] = lit > d[3] ? lit : d[3];
            } else {
                ((Uint32 *)out)[3] = kind == W_OWN ? ((const Uint32 *)src)[own] : 0x3F800000;
            }
        }
#endif
    }
    return near;
}

/* weighted vertices (x y z, a normal, and a word: the place it adds to and its weight): a place's vertex is the sum
   of its parts under each part's own matrix, one chunk a part. part 0 starts the sums (the view's x, y, z and the
   light), 1 adds to them, any other adds and finishes the place as a screen vertex */
static Sint32 to_screen_weighted(const Float *src, Float *buf, Sint32 n, Uint32 part)
{
    const Float *m = own_matrix_cur();
    Float d[4], p[4], q[4], nv[4], lit, w, depth, inv, *e;
    Uint32 word;
    Sint32 near = 0;

    light_for_model(m, d);
    for (; n > 0; n--, src += 7) {
        Sint32 k;
        p[0] = src[0], p[1] = src[1], p[2] = src[2], p[3] = 1.0f;
        for (k = 0; k < 3; k++)
            q[k] = (Float)((double)p[0] * m[k] + (double)p[1] * m[4 + k] + (double)p[2] * m[8 + k] + (double)p[3] * m[12 + k]);
        nv[0] = src[3], nv[1] = src[4], nv[2] = src[5], nv[3] = 1.0f;
        lit = dot4(d, nv);
        word = ((const Uint32 *)src)[6];
        e = buf + (Sint32)(Sint16)word * 4;
        w = (Float)(Sint32)(word >> 16) * nj_tiny;
        if (part == 0) {
            e[0] = q[0] * w, e[1] = q[1] * w, e[2] = q[2] * w, e[3] = lit * w;
            continue;
        }
        q[0] = fused(w, q[0], e[0]), q[1] = fused(w, q[1], e[1]), q[2] = fused(w, q[2], e[2]);
        lit = fused(w, lit, e[3]);
        if (part == 1) {
            e[0] = q[0], e[1] = q[1], e[2] = q[2], e[3] = lit;
            continue;
        }
        depth = -q[2], inv = 1.0f / depth;
        if (!(depth > 1.0f))
            near++;
        e[0] = q[0] * _nj_screen_.xad * inv + _nj_screen_.cx;
        e[1] = q[1] * _nj_screen_.yad * inv + _nj_screen_.cy;
        e[2] = inv;
        e[3] = lit > d[3] ? lit : d[3];
    }
    return near;
}

/* the model's vertex list: each chunk is its head (the kind in the low byte), its size, its first place and its
   count, then the vertices. Returns the last chunk's kind (NJD_CV_D8 for any whose vertices carry a colour): the
   polygon list needs to know whether the fourth words are colours or light */
static Sint32 easy_vertices(const Sint16 *list, Float *vbuf)
{
    Sint32 last = 0;

    for (;;) {
        Sint32 head = *list++, kind, count, near;
        Uint32 size;
        const Float *src;
        Float *out;

        if (head == NJD_CE)
            return last;
        size = (Uint16)*list++;
        out = vbuf + *list++ * 4;
        count = *list++;
        src = (const Float *)list;
        if (!(head & 0x8000))               /* (set: it goes on with the chunks before, a weighted model's parts) */
            nj_cnk_near = nj_cnk_total = 0;
        head &= ~0x8000;
        kind = head & 0xFF;
        _nj_calc_vertex_ += count;
        switch (kind) {
        case NJD_CV:       near = to_screen(src, out, count, 3, W_ONE, 0); break;
        case NJD_CV_D8:    near = to_screen(src, out, count, 4, W_OWN, 3); break;
        case NJD_CV_UF:    near = to_screen(src, out, count, 4, W_ONE, 0); break;
        case NJD_CV_VN:    near = to_screen(src, out, count, 6, W_LIT, 0); break;
        case NJD_CV_VN_D8: near = to_screen(src, out, count, 7, W_OWN, 6); head = NJD_CV_D8; break;
        case NJD_CV_VN_UF: near = to_screen(src, out, count, 7, W_LIT, 0); break;
        case NJD_CV_VN_NF: near = to_screen_weighted(src, out, count, (Uint32)head >> 8 & 0xFF); break;
        default:           near = count; break;
        }
        nj_cnk_near += near;
        /* a weighted chunk's vertices count once, with its last part */
        if (kind != NJD_CV_VN_NF || (head & 0xFF00) == 0x200)
            nj_cnk_total += count;
        last = head;
        list += size * 2 - 2;
    }
}

/* ---- step 2: the strips ---- */

/* the PowerVR words the chunks before a strip chunk leave in the library's state: a blend chunk's or a material
   chunk's head carries the blend factors */
static void set_blend(Uint32 head)
{
    if (nj_flags & FLAG_BLEND_OVERRIDE)
        head = nj_cnk_blend_override;
    nj_param[2] = (nj_param[2] & 0x00FFFFFF) | (head & 0x3F00) << 18 | (head & 0xC000) << 10;
}

/* a texture chunk: the texture's size and texture word from the current list's entry id, and from the chunk the
   mip adjust and filter (its head), the flip and clamp (id's top bits). Returns the texture's kind */
static Uint32 set_texture(Uint32 head, Uint32 id)
{
    NJS_TEXLIST *list = (NJS_TEXLIST *)nj_param[10];
    const NJS_TEXMANAGE *t = (const NJS_TEXMANAGE *)list->textures[id & NJD_TID_MASK].texaddr;

    nj_param[3] = t->texparam;
    nj_param[2] = (nj_param[2] & 0xFFF800C0) | (head & 0xF000) << 3 | (head & 0x0F00) | (id & 0xE000) >> 1 | (t->tspparam & 0x3F);
    return t->texsys->texsurface.Type >> 16;
}

/* a colour's four bytes (two words: g b, then a r) as floats a r g b */
static void colour(const Sint16 *p, Float *c)
{
    const Float k = 0.00392157f;
    Uint32 lo = (Uint16)p[0], hi = (Uint16)p[1];

    c[0] = (Float)(hi >> 8) * k, c[1] = (Float)(hi & 0xFF) * k, c[2] = (Float)(lo >> 8) * k, c[3] = (Float)(lo & 0xFF) * k;
}

/* a material chunk: the colours its kind's bits name (1 diffuse, 2 ambient, 4 specular), in that order; the game's
   constant material may stand for the diffuse, or be added to it; then the blend its head carries */
static void set_material(Uint32 head, const Sint16 *p, Float *diffuse, Float *ambient, Float *specular)
{
    Uint32 has = (head & 0xFF) - NJD_MATOFF;

    if (has & 1) {
        if (nj_flags & FLAG_CONSTANT_MATERIAL) {
            diffuse[0] = _nj_constant_material_.a, diffuse[1] = _nj_constant_material_.r;
            diffuse[2] = _nj_constant_material_.g, diffuse[3] = _nj_constant_material_.b;
        } else if (diffuse != 0) {
            colour(p, diffuse);
            if (nj_flags & FLAG_OFFSET_MATERIAL) {
                const Float k = 0.00392157f;
                Uint32 lo = (Uint16)p[0], hi = (Uint16)p[1];
                diffuse[0] = fused(k, (Float)(hi >> 8), _nj_constant_material_.a);
                diffuse[1] = fused(k, (Float)(hi & 0xFF), _nj_constant_material_.r);
                diffuse[2] = fused(k, (Float)(lo >> 8), _nj_constant_material_.g);
                diffuse[3] = fused(k, (Float)(lo & 0xFF), _nj_constant_material_.b);
            }
        }
        p += 2;
    }
    if (has & 2) {
        if (ambient != 0)
            colour(p, ambient);
        p += 2;
    }
    if ((has & 4) && specular != 0)
        colour(p, specular);
    set_blend(head);
}

/* what a strip chunk's corners are drawn with */
typedef struct {
    const RD_STATE *state;
    int textured;
    int packed;             /* Easy: the vertices' fourth words are colours as they stand; else light on the face colour */
    int flat;
    int tested;
    Float uv_scale;
    Float face[4], shine[4];    /* Easy: the face colour the light scales, and the colour its excess adds */
    Float mul[4], add[3];       /* multi-light: the alpha's and the three colours' factors, and what is added */
} RUN;

unsigned own_cnk_bumps, own_cnk_undone;

static RD_VTX strip[STRIP_MOST];
static int strip_n;

/* the state for a run: how (HOW_...) to the control word's bits, then the words as an opaque or a translucent
   polygon carries them */
#define HOW_TEXTURED    1
#define HOW_NO_OFFSET   2
#define HOW_TRANSLUCENT 8
#define HOW_INTENSITY   16
#define HOW_FLAT        32
static const RD_STATE *state_for(Uint32 how)
{
    Uint32 pcw = (how & HOW_TEXTURED ? 8 : 0) | (how & HOW_NO_OFFSET ? 0 : 4) | (how & 4 ? 0x10 : 0) |
                 (how & HOW_TRANSLUCENT ? 0x2000000 : 0) | (how & HOW_INTENSITY ? 0x20 : 0) | (how & HOW_FLAT ? 0 : 2);
    Uint32 tsp;

    nj_param[0] = (nj_param[0] & 0xF0FFFF00) | pcw;
    if (how & HOW_TRANSLUCENT) {
        if (nj_flags & FLAG_SHADOW)
            nj_param[0] |= 0x80;
        tsp = nj_param[2] | 0x00100000;
    } else {
        if (nj_flags & (FLAG_SHADOW | FLAG_SHADOW_OPAQUE))
            nj_param[0] |= 0x80;
        tsp = (nj_param[2] & 0x03EFFFFF) | 0x20000000;
    }
    return ika_ta_own_state(nj_param[0], nj_param[1], tsp, nj_param[3]);
}

RD_VTX *own_cnk_corner(void)
{
    static RD_VTX spare;
    return strip_n == STRIP_MOST ? &spare : &strip[strip_n++];
}

void own_cnk_strip(const RD_STATE *state, int tested)
{
    ika_ta_own_strip(state, strip, strip_n, tested);
    strip_n = 0;
}

static void strip_end(const RUN *r) { own_cnk_strip(r->state, r->tested); }

/* a strip chunk's vertex: its place's entry, then for a textured chunk its u and v */
typedef struct { const Float *e; const Sint16 *uv; } VTX;

/* a corner where a triangle's edge meets depth 1, or one of the triangle's own: Easy's fourth word, or the
   multi-light colours */
typedef struct { Float x, y, z, u, v; Uint32 w; Float a, r, g, b; } CUT;

/* a colour's four bytes each moved t of the way from p's to q's */
Uint32 own_cnk_between_colours(Float t, Uint32 p, Uint32 q)
{
    Uint32 out = 0;
    Sint32 k;

    for (k = 24; k >= 0; k -= 8) {
        Float from = (Float)(Sint32)(p >> k & 0xFF), to = (Float)(Sint32)(q >> k & 0xFF);
        out |= (Uint32)(Sint32)fused(t, to - from, from) << k;
    }
    return out;
}

/* which sides of the screen a vertex (x, y, 1/depth) is past (1 left, 2 right, 4 above, 8 below); one behind the
   viewer is mirrored through the screen's corner, so it is taken as past the sides opposite to where it shows */
static int sides(const Float *e)
{
    if (0.0f <= e[2])
        return (e[0] < 0.0f) | (640.0f < e[0] ? 2 : 0) | (e[1] < 0.0f ? 4 : 0) | (480.0f < e[1] ? 8 : 0);
    return (e[0] <= 0.0f ? 2 : 1) | (e[1] <= 0.0f ? 8 : 4);
}

/* every corner (x, y) past the same side of the screen (640 by 480, a pixel's margin), on the floats' bits: below
   -1 is the sign with more than 1.0's bits, above 641 no sign and more than 641.0's (the Cortex-A9 stalls on a float
   comparison, and this is asked of every triangle) */
static inline int off_screen(const Float *a, const Float *b, const Float *c)
{
    Uint32 ax = word_of(a[0]), ay = word_of(a[1]), bx = word_of(b[0]), by = word_of(b[1]);
    Uint32 cx = word_of(c[0]), cy = word_of(c[1]);

    return ((ax > 0xBF800000u) & (bx > 0xBF800000u) & (cx > 0xBF800000u)) |
           (((Sint32)ax > 0x44204000) & ((Sint32)bx > 0x44204000) & ((Sint32)cx > 0x44204000)) |
           ((ay > 0xBF800000u) & (by > 0xBF800000u) & (cy > 0xBF800000u)) |
           (((Sint32)ay > 0x43F08000) & ((Sint32)by > 0x43F08000) & ((Sint32)cy > 0x43F08000));
}

/* The two walks of a strip chunk below are written once and made twice, for the Easy models' vertices and the
   multi-light ones': FORMAT says how an entry lies and how its corner goes out. (Each is always inlined into its
   two callers, where the format is a constant.) */
typedef struct {
    int floats;                                 /* an entry's */
    int xy;                                     /* where its screen x is; y and 1/depth follow */
    void (*put)(const RUN *r, const VTX *v);    /* a corner out */
    int (*front)(const Float *e);               /* in front of depth 1 */
    int (*some)(const Float *e);                /* enough in front for its triangle to be cut and drawn */
    void (*cut)(RUN *r, const VTX *tri);
} FORMAT;

/* which triangles of a strip go out */
enum { KEEP_EVERY, KEEP_ON_SCREEN, KEEP_FACING };

static inline __attribute__((always_inline)) const Sint16 *
next_vtx(const RUN *r, const Sint16 *p, const Float *vbuf, int floats, VTX *v)
{
    v->e = vbuf + *p++ * floats;
    v->uv = p;
    return r->textured ? p + 2 : p;
}

/* strips with every vertex in front. A strip is its count (negative: wound the other way) and its vertices, each
   from the third followed by `skip` words of the game's own. It is walked as triangles: one that faces the viewer and
   touches the screen goes out, and the triangles that follow each other out are one strip. KEEP_ON_SCREEN: a chunk
   seen from both sides or seen through, whose triangles all go out but those off the screen; KEEP_EVERY: the strips as
   they are */
static inline __attribute__((always_inline)) void
strips_in_front(RUN *r, const Sint16 *p, Sint32 flags, const Float *vbuf, int keep, const FORMAT f)
{
    Sint32 strips = flags & 0x3FFF, skip = (Uint32)flags >> 14 & 3, walked = 0, written = 0;
    Uint32 least = keep == KEEP_FACING && &rd_gl1_cull_bits != 0 ? rd_gl1_cull_bits : 0;

    r->tested = least != 0;
    for (; strips > 0; strips--) {
        Sint32 n = *p++, out = 0;
        Uint32 turn = nj_flags & FLAG_MIRROR;       /* which way the next triangle is wound, as a float's sign */
        VTX a, b, c;

        if (n < 0)
            n = -n, turn ^= 0x80000000u;
        walked += n;
        if (n < 3) {
            p += n * (r->textured ? 3 : 1);
            if (keep == KEEP_EVERY)
                written += n;
            continue;
        }
        p = next_vtx(r, p, vbuf, f.floats, &a);
        p = next_vtx(r, p, vbuf, f.floats, &b);
        c = b;
        for (n -= 2; n > 0; n--) {
            const Float *ea, *eb, *ec;
            Uint32 side;
            int goes;

            p = next_vtx(r, p, vbuf, f.floats, &c) + skip;
            ea = a.e + f.xy, eb = b.e + f.xy, ec = c.e + f.xy;
            if (keep == KEEP_EVERY) {
                goes = 1;
            } else {
                /* twice the triangle's area, signed by its winding on the screen: it faces the viewer when, the
                   strip's turn taken off, that is below zero (and not a NaN) */
                side = word_of((ec[0] - eb[0]) * (ea[1] - eb[1]) - (ec[1] - eb[1]) * (ea[0] - eb[0])) ^ turn;
                turn ^= 0x80000000u;
                goes = (keep == KEEP_ON_SCREEN ||
                        (side - 0x80000001u <= 0xFF800000u - 0x80000001u && (side & 0x7FFFFFFFu) >= least)) &&
                       !off_screen(ea, eb, ec);
            }
            if (goes) {
                if (out == 0)
                    f.put(r, &a), out = 1;
                f.put(r, &b), out++;
            } else if (out != 0) {
                f.put(r, &b);
                strip_end(r);
                written += out + 1, out = 0;
            }
            a = b, b = c;
        }
        if (out != 0) {
            f.put(r, &c);
            strip_end(r);
            written += out + 1;
        }
    }
    _nj_draw_polygon_ += written;
    _nj_calc_polygon_ += walked;
    if (keep != KEEP_EVERY && f.floats == 4)
        cnk_easy_tris[0] += (unsigned)walked, cnk_easy_tris[1] += (unsigned)written;
}

/* strips of a model some of whose vertices are not in front: the triangles wholly in front go out as they come, one
   that is not ends the strip and, when enough of it is in front, is cut */
static inline __attribute__((always_inline)) void
strips_near(RUN *r, const Sint16 *p, Sint32 flags, const Float *vbuf, const FORMAT f)
{
    Sint32 strips = flags & 0x3FFF, skip = (Uint32)flags >> 14 & 3, walked = 0, written = 0;

    r->tested = 0;
    for (; strips > 0; strips--) {
        Sint32 n = *p++, out = 0;
        VTX t[3];

        if (n < 0)
            n = -n;
        walked += n;
        p = next_vtx(r, p, vbuf, f.floats, &t[0]);
        p = next_vtx(r, p, vbuf, f.floats, &t[1]);
        t[2] = t[1];
        for (n -= 2; n > 0; n--) {
            p = next_vtx(r, p, vbuf, f.floats, &t[2]) + skip;
            if (f.front(t[0].e) && f.front(t[1].e) && f.front(t[2].e)) {
                if (out == 0)
                    f.put(r, &t[0]), out = 1;
                f.put(r, &t[1]), out++;
            } else {
                if (out != 0) {
                    f.put(r, &t[1]);
                    strip_end(r);
                    written += out + 1, out = 0;
                }
                if (f.some(t[0].e) || f.some(t[1].e) || f.some(t[2].e))
                    f.cut(r, t);
            }
            t[0] = t[1], t[1] = t[2];
        }
        if (out != 0) {
            f.put(r, &t[2]);
            strip_end(r);
            written += out + 1;
        }
    }
    _nj_draw_polygon_ += written;
    _nj_calc_polygon_ += walked;
}

/* a cut triangle's three or four corners as a strip: the fourth goes third */
#define CUT_STRIP(R, OUT, N, PUT) { \
    (R)->tested = 0; \
    PUT((R), &(OUT)[0]); \
    PUT((R), &(OUT)[1]); \
    if ((N) != 3) \
        PUT((R), &(OUT)[3]); \
    PUT((R), &(OUT)[2]); \
    strip_end(R); \
    _nj_draw_polygon_ += (N); \
}

/* ---- the Easy models' strips ---- */

/* an Easy corner out: w is the vertex's fourth word */
static inline void easy_corner(const RUN *r, Float x, Float y, Float z, Uint32 w, Float u, Float v)
{
    RD_VTX *o = own_cnk_corner();

    o->x = x, o->y = y, o->z = z, o->u = u, o->v = v;
    if (r->packed) {
        o->base = w;
        o->offset = r->textured ? word_of(float_of(w) - 1.0f) : 0;
    } else {
        Float lit = float_of(w);
        o->base = pack4(r->face[0], r->face[1] * lit, r->face[2] * lit, r->face[3] * lit);
        if (r->textured) {
            Float over = lit - 1.0f;        /* what the light adds past the texture's own colour */
            o->offset = pack4(r->shine[0], r->shine[1] * over, r->shine[2] * over, r->shine[3] * over);
        } else {
            o->offset = 0;
        }
    }
}

static inline void easy_put(const RUN *r, const VTX *v)
{
    Float tu = 0.0f, tv = 0.0f;

    if (r->textured)
        tu = (Float)v->uv[0] * r->uv_scale, tv = (Float)v->uv[1] * r->uv_scale;
    easy_corner(r, v->e[0], v->e[1], v->e[2], ((const Uint32 *)v->e)[3], tu, tv);
}

static void easy_put_cut(const RUN *r, const CUT *c) { easy_corner(r, c->x, c->y, c->z, c->w, c->u, c->v); }

/* an Easy vertex is in front when its 1/depth is above 0 and not above 1; strictly, when below 1 */
static inline int easy_front(const Float *e) { return e[2] > 0.0f && !(e[2] > 1.0f); }
static inline int easy_well_front(const Float *e) { return e[2] > 0.0f && 1.0f > e[2]; }

/* a triangle that reaches behind depth 1, cut there: what is in front is a triangle or a quad, drawn as a strip of
   three or four. The cut is made in the view (a corner's x and y from the screen's centre, times its depth), and at
   depth 1 the view's x and y are the screen's again */
static void easy_cut(RUN *r, const VTX *tri)
{
    struct { Float vx, vy, depth; CUT c; } in[3], *p, *q;
    CUT out[4];
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, t;
    Sint32 i, n = 0, p_behind, q_behind;

    if (nj_flags & FLAG_NO_NEAR_CLIP)
        return;
    if (sides(tri[0].e) & sides(tri[1].e) & sides(tri[2].e))
        return;
    memset(out, 0, sizeof out);
    for (i = 0; i < 3; i++) {
        const Float *e = tri[i].e;
        in[i].depth = 1.0f / e[2];
        in[i].vx = (e[0] - cx) * in[i].depth;
        in[i].vy = (e[1] - cy) * in[i].depth;
        memset(&in[i].c, 0, sizeof in[i].c);
        in[i].c.x = e[0], in[i].c.y = e[1], in[i].c.z = e[2], in[i].c.w = ((const Uint32 *)e)[3];
        if (r->textured)
            in[i].c.u = (Float)tri[i].uv[0] * r->uv_scale, in[i].c.v = (Float)tri[i].uv[1] * r->uv_scale;
    }
    p = &in[2], p_behind = !(p->depth > 1.0f);
    for (i = 0; i < 3; i++) {
        q = &in[i], q_behind = !(q->depth > 1.0f);
        if (p_behind != q_behind) {         /* the edge from p to q crosses: the corner where it does */
            CUT *o = &out[n++];
            t = (1.0f + -p->depth) / (q->depth - p->depth);
            o->x = fused(t, q->vx - p->vx, p->vx) + cx;
            o->y = fused(t, q->vy - p->vy, p->vy) + cy;
            o->z = 1.0f;
            o->u = fused(t, q->c.u - p->c.u, p->c.u);
            o->v = fused(t, q->c.v - p->c.v, p->c.v);
            o->w = r->packed ? own_cnk_between_colours(t, p->c.w, q->c.w)
                             : word_of(fused(t, float_of(q->c.w) - float_of(p->c.w), float_of(p->c.w)));
        }
        if (!q_behind)
            out[n++] = q->c;
        p = q, p_behind = q_behind;
    }
    if (r->flat)                            /* one colour a face: the triangle's last corner's, the strip's last two */
        out[2].w = out[3].w = in[2].c.w;
    CUT_STRIP(r, out, n, easy_put_cut);
}

static const FORMAT easy_format = { 4, 0, easy_put, easy_front, easy_well_front, easy_cut };

/* a strip chunk drawn: head is the chunk's (its kind, and above it the strips' attributes) */
static void easy_strips(Sint32 head, const Sint16 *p, Sint32 flags, Sint32 vtype, Sint32 near, const Float *vbuf)
{
    Sint32 kind = head & 0xFF;
    Uint32 how;
    RUN r;

    if (kind != NJD_CS && kind != NJD_CS_UVN && kind != NJD_CS_UVH)
        return;
    if (nj_flags & FLAG_CONSTANT_ATTR)
        head = (Uint16)((head & _nj_constant_attr_and_) | _nj_constant_attr_or_);
    /* of the strips' attributes: no specular (the offset colour is not used), seen through (the translucent list),
       flat shaded */
    how = (Uint32)((Sint16)head >> 8) & ((NJD_FST_IS | NJD_FST_UA | NJD_FST_FL) >> NJD_FST_SHIFT);
    _nj_flat_model_flag_ = how & HOW_FLAT;
    cnk_easy_both = ((Sint16)head >> 8) & ((NJD_FST_UA | NJD_FST_DB) >> NJD_FST_SHIFT);
    memset(&r, 0, sizeof r);
    r.textured = kind != NJD_CS;
    r.packed = vtype == NJD_CV_D8;
    r.flat = (how & HOW_FLAT) != 0;
    r.uv_scale = kind == NJD_CS_UVN ? 1.0f / 256.0f : 1.0f / 1024.0f;
    if (r.textured) {
        if (near == 0)
            cnk_easy_count[cnk_easy_both >> 3 & 3]++;
        if (r.packed) {
            how |= HOW_TEXTURED | HOW_NO_OFFSET;
        } else {
            how |= HOW_TEXTURED | HOW_INTENSITY;
            memcpy(r.face, _nj_lcolor_easy, sizeof r.face);
            if (!(how & HOW_NO_OFFSET))
                memcpy(r.shine, nj_cnk_easy_specular, sizeof r.shine);
        }
    } else if (!r.packed) {
        how |= HOW_INTENSITY;
        r.face[0] = nj_cnk_easy_diffuse[0];
        r.face[1] = nj_cnk_easy_diffuse[1] * _nj_lcolor_easy[1];
        r.face[2] = nj_cnk_easy_diffuse[2] * _nj_lcolor_easy[2];
        r.face[3] = nj_cnk_easy_diffuse[3] * _nj_lcolor_easy[3];
    }
    r.state = state_for(how);
    if (near == 0)
        strips_in_front(&r, p, flags, vbuf, cnk_easy_both ? KEEP_ON_SCREEN : KEEP_FACING, easy_format);
    else
        strips_near(&r, p, flags, vbuf, easy_format);
}

/* the chunks of a polygon list before its strips: a blend (kept lists are the caller's to walk), a texture, a
   material. Returns the list after the chunk, or NULL when the chunk is not one of these */
const Sint16 *own_cnk_set_up(const Sint16 *p, Float *diffuse, Float *ambient, Float *specular, int bumps)
{
    Sint32 head = *p++, kind = head & 0xFF, size;

    if (kind == NJD_CB_BA) {
        set_blend(head);
    } else if (kind >= NJD_TINYOFF && kind < NJD_MATOFF) {
        Uint32 id = (Uint16)*p++;
        if ((Uint8)set_texture(head, id) == TEXTURE_BUMP && bumps && (*p & 0x18)) {
            /* a bump map's six words follow: not drawn as one (the game has none: OWNLIB_PLAN.md) */
            own_cnk_bumps++;
            p += 8;
        }
    } else if (kind >= NJD_MATOFF && kind < NJD_STRIPOFF) {
        size = *p++;
        set_material(head, p, diffuse, ambient, specular);
        p += size;
    } else if (kind >= NJD_TINYOFF) {
        return 0;
    }
    return p;
}

/* the model's polygon list. vtype: what the vertex list's last chunk was; near: how many of its vertices are not in
   front of depth 1 */
static void easy_polygons(const Sint16 *p, Sint32 vtype, Sint32 near, const Float *vbuf)
{
    for (;;) {
        Sint32 head = *p, kind = head & 0xFF, size;
        const Sint16 *next;

        if ((Uint16)head == NJD_CE)
            return;
        if (kind == NJD_CB_CP) {            /* the list from here kept under a number, for a later model */
            nj_cnk_cache[head >> 8 & 0xFF] = (Sint16 *)(p + 1);
            nj_cnk_depth++;
            return;
        }
        if (kind == NJD_CB_DP) {            /* a kept list drawn with this model's vertices */
            easy_polygons(nj_cnk_cache[head >> 8 & 0xFF], vtype, near, vbuf);
            nj_cnk_depth--;
        }
        next = own_cnk_set_up(p, nj_cnk_easy_diffuse, 0, nj_cnk_easy_specular, 1);
        if (next != 0) {
            if (kind >= NJD_MATOFF && kind < NJD_STRIPOFF)
                _nj_lcolor_easy[0] = nj_cnk_easy_diffuse[0];
            p = next;
            continue;
        }
        size = (Uint16)p[1];
        if (near < nj_cnk_total)            /* (else every vertex is behind) */
            easy_strips(head, p + 3, p[2], vtype, near, vbuf);
        p += 2 + size;
    }
}

/* -1 for a model the view's clip leaves out (asked for by the mode flag, of a model with a radius), else 0 */
Sint32 njCnkEasyDrawModel(NJS_CNK_MODEL *model)
{
    Float *vbuf = (Float *)_nj_vertex_buf_;
    Sint32 vtype = 0;

    if ((nj_flags & FLAG_MODEL_CLIP) && model->r > 0.0f && njCnkModelClip(model))
        return -1;
    if (model->vlist != 0)
        vtype = easy_vertices((const Sint16 *)model->vlist, vbuf);
    if (model->plist != 0) {
        nj_cnk_vtype = (Uint32)vtype;
        easy_polygons(model->plist, vtype, nj_cnk_near, vbuf);
    }
    return 0;
}

void njCnkEasyDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkEasyDrawModel);
}

/* ---- the multi-light models ---- */

/* The game's other way to light a model (njCnkEasyMultiDrawModel): up to six lights, each a direction or a point
   with a reach, each of its own colour, summed at every vertex in the view; the material's ambient is added to the
   sum. A screen vertex here is 32 bytes: the depth, x, y, 1/depth, an alpha, and the lights' red, green and blue.
   A model that reaches into the depth queue (a far band the game sets, where things fade out) is drawn seen
   through, each vertex's alpha its fade. */

/* the light set as the library's setters keep it (nj_mat_a, by bytes): at 0x50 three bits a light (on, a point, the
   last), at 0x54 the set's ambient, from 0x60 a record of eight floats a light: its direction or place in the view,
   a point's far and near reach squared, its colour */
extern Uint32 nj_mat_a[48];
#define LIGHT_AMBIENT   ((const Float *)nj_mat_a + 21)

DEPTH_QUEUE nj_cnk_dq;                      /* where the fade begins and is complete, 1 / the band, and: this model fades */
Float nj_cnk_multi_diffuse[4], nj_cnk_multi_ambient[4];

/* the lights' sum at the view's point p with the normal n (its fourth 0) */
void own_cnk_lights(const Uint32 *set, const Float *p, const Float *n, Float *c)
{
    Uint32 f = set[20];
    const Float *l = (const Float *)set + 24;

    c[0] = c[1] = c[2] = 0.0f;
    for (;; l += 8) {
        Uint32 on = f & 1, point = f & 2, last = f & 4;
        Float d[4], dot;

        f = f >> 3 | f << 29;
        if (on && !point) {
            d[0] = l[0], d[1] = l[1], d[2] = l[2], d[3] = 0.0f;
            dot = dot4(d, n);
            if (0.0f > dot) {               /* the normal faces against the light's way */
                c[0] = fused(-dot, l[5], c[0]), c[1] = fused(-dot, l[6], c[1]), c[2] = fused(-dot, l[7], c[2]);
            }
        } else if (on) {
            Float far2, inv;
            d[0] = l[0] - p[0], d[1] = l[1] - p[1], d[2] = l[2] - p[2], d[3] = 0.0f;
            dot = dot4(d, n);
            far2 = dot4(d, d);
            inv = 1.0f / sqrtf(far2);
            if (dot > 0.0f && l[3] > far2) {    /* it faces the point, within its far reach */
                dot = dot * inv;
                if (far2 > l[4])                /* past its near reach it falls off with the distance squared */
                    dot = dot * l[4] * (inv * inv);
                c[0] = fused(dot, l[5], c[0]), c[1] = fused(dot, l[6], c[1]), c[2] = fused(dot, l[7], c[2]);
            }
        }
        if (last)
            return;
    }
}

/* the depth queue's fade at a depth: 1 before the band, 0 past it */
Float own_cnk_fade(Float depth)
{
    if (!(depth > nj_cnk_dq.near_z))
        return 1.0f;
    if (!(nj_cnk_dq.far_z > depth))
        return 0.0f;
    return 1.0f - (depth - nj_cnk_dq.near_z) * nj_cnk_dq.scale;
}

/* (x, y, z, w) through the matrix's first three rows, each sum in double and rounded once */
void own_cnk_through(const Float *m, const Float *p, Float w, Float *out)
{
    Sint32 k;

    for (k = 0; k < 3; k++)
        out[k] = (Float)((double)p[0] * m[k] + (double)p[1] * m[4 + k] + (double)p[2] * m[8 + k] + (double)w * m[12 + k]);
}

/* a vertex in the view (p, its normal n) made the screen's: the lights summed, the entry written. tint: a vertex's
   own colour word, whose bytes over 128 scale the lights' colours and make the alpha; 0xFFFFFFFF... none */
static int multi_finish(Float *e, const Float *p, Float *n, const Uint32 *tint)
{
    Float c[3], depth = -p[2], inv, alpha = 1.0f;

    n[3] = 0.0f;
    own_cnk_lights(nj_mat_a, p, n, c);
    if (tint != 0) {
        const Float k = 1.0f / 128.0f;
        Uint32 d = *tint;
        c[2] = c[2] * ((Float)(Sint32)(d & 0xFF) * k);
        c[1] = c[1] * ((Float)(Sint32)(d >> 8 & 0xFF) * k);
        c[0] = c[0] * ((Float)(Sint32)(d >> 16 & 0xFF) * k);
        alpha = (Float)(Sint32)(d >> 24) * k;
    }
    if (nj_cnk_dq.on)
        alpha = tint != 0 ? alpha * own_cnk_fade(depth) : own_cnk_fade(depth);
    inv = 1.0f / depth;
    e[0] = depth;
    e[1] = fused(inv, _nj_screen_.xad * p[0], _nj_screen_.cx);
    e[2] = fused(inv, _nj_screen_.yad * p[1], _nj_screen_.cy);
    e[3] = inv;
    e[4] = alpha;
    e[5] = c[0], e[6] = c[1], e[7] = c[2];
    return 1.0f > depth;
}

/* The same vertices made the quick way (own_cnk_quick: the MiSTer's default; IKA_OWN_QUICK=0 or 1 says): single
   precision sums, and a light that is a direction met in the model's own space (its direction through the matrix's
   turn backwards, once a chunk), so that a normal is not turned at all unless a point light needs it in the view. The
   sums round other than the way above, in the last place: the pictures differ by a level of a colour here and there
   (OWNLIB_PLAN.md says how much), and this way is not the one compared strip by strip with the decompiled library.
   count vertices of stride floats (6, or 7 with a colour word last) from src to the entries at out */
int own_cnk_quick = -1;

static Sint32 multi_quick(const Float *src, Float *out, Sint32 count, int stride)
{
    const Float *m = own_matrix_cur();
    struct { Float l[3], far2, near2, col[3]; int point; } light[6];
    Float xad = _nj_screen_.xad, yad = _nj_screen_.yad, cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Uint32 f = nj_mat_a[20];
    const Float *rec = (const Float *)nj_mat_a + 24;
    Sint32 lights = 0, points = 0, near = 0, k;
    int fades = nj_cnk_dq.on != 0;

    for (;; rec += 8) {
        Uint32 on = f & 1, point = f & 2, last = f & 4;
        f = f >> 3 | f << 29;
        if (on) {
            light[lights].point = point != 0;
            if (point) {
                light[lights].l[0] = rec[0], light[lights].l[1] = rec[1], light[lights].l[2] = rec[2];
                points++;
            } else {
                for (k = 0; k < 3; k++)
                    light[lights].l[k] = rec[0] * m[4 * k] + rec[1] * m[4 * k + 1] + rec[2] * m[4 * k + 2];
            }
            light[lights].far2 = rec[3], light[lights].near2 = rec[4];
            light[lights].col[0] = rec[5], light[lights].col[1] = rec[6], light[lights].col[2] = rec[7];
            lights++;
        }
        if (last)
            break;
    }
    for (; count > 0; count--, src += stride, out += 8) {
        Float x = src[0], y = src[1], z = src[2], nx = src[3], ny = src[4], nz = src[5];
        Float px = m[0] * x + m[4] * y + m[8] * z + m[12];
        Float py = m[1] * x + m[5] * y + m[9] * z + m[13];
        Float depth = -(m[2] * x + m[6] * y + m[10] * z + m[14]), inv = 1.0f / depth;
        Float vx = 0.0f, vy = 0.0f, vz = 0.0f, r = 0.0f, g = 0.0f, b = 0.0f, alpha = 1.0f;

        if (points) {
            vx = m[0] * nx + m[4] * ny + m[8] * nz;
            vy = m[1] * nx + m[5] * ny + m[9] * nz;
            vz = m[2] * nx + m[6] * ny + m[10] * nz;
        }
        for (k = 0; k < lights; k++) {
            Float dot;
            if (!light[k].point) {
                dot = light[k].l[0] * nx + light[k].l[1] * ny + light[k].l[2] * nz;
                if (dot < 0.0f)
                    r -= dot * light[k].col[0], g -= dot * light[k].col[1], b -= dot * light[k].col[2];
            } else {
                Float dx = light[k].l[0] - px, dy = light[k].l[1] - py, dz = light[k].l[2] + depth;
                Float far2 = dx * dx + dy * dy + dz * dz;
                dot = dx * vx + dy * vy + dz * vz;
                if (dot > 0.0f && light[k].far2 > far2) {
                    Float one = 1.0f / sqrtf(far2);
                    dot = dot * one;
                    if (far2 > light[k].near2)
                        dot = dot * light[k].near2 * (one * one);
                    r += dot * light[k].col[0], g += dot * light[k].col[1], b += dot * light[k].col[2];
                }
            }
        }
        if (stride == 7) {
            const Float one128 = 1.0f / 128.0f;
            Uint32 d = ((const Uint32 *)src)[6];
            b = b * ((Float)(Sint32)(d & 0xFF) * one128);
            g = g * ((Float)(Sint32)(d >> 8 & 0xFF) * one128);
            r = r * ((Float)(Sint32)(d >> 16 & 0xFF) * one128);
            alpha = (Float)(Sint32)(d >> 24) * one128;
        }
        if (fades)
            alpha = stride == 7 ? alpha * own_cnk_fade(depth) : own_cnk_fade(depth);
        if (1.0f > depth)
            near++;
        out[0] = depth;
        out[1] = px * xad * inv + cx;
        out[2] = py * yad * inv + cy;
        out[3] = inv;
        out[4] = alpha, out[5] = r, out[6] = g, out[7] = b;
    }
    return near;
}

/* the model's vertex list, to 32-byte entries. Only vertices with a normal are lit (alone, with a colour, or
   weighted: as the Easy ones, a place's sums made part by part); any other kind writes nothing */
static void multi_vertices(const Sint16 *list, Float *vbuf)
{
    const Float *m = own_matrix_cur();

    for (;;) {
        Sint32 head = *list++, kind, count, near = 0, i;
        Uint32 size, part;
        const Float *src;
        Float *out, p[4], n[4];

        if (head == NJD_CE)
            return;
        size = (Uint16)*list++;
        out = vbuf + *list++ * 8;
        count = *list++;
        src = (const Float *)list;
        if (!(head & 0x8000))
            nj_cnk_near = nj_cnk_total = 0;
        head &= ~0x8000;
        kind = head & 0xFF;
        part = (Uint32)head >> 8 & 0xFF;
        _nj_calc_vertex_ += count;
        switch (kind) {
        case NJD_CV_VN:
        case NJD_CV_VN_D8:
            if (own_cnk_quick > 0) {
                near = multi_quick(src, out, count, kind == NJD_CV_VN ? 6 : 7);
                break;
            }
            for (i = 0; i < count; i++, src += kind == NJD_CV_VN ? 6 : 7) {
                own_cnk_through(m, src, 1.0f, p);
                own_cnk_through(m, src + 3, 0.0f, n);
                near += multi_finish(out + 8 * i, p, n, kind == NJD_CV_VN ? 0 : (const Uint32 *)src + 6);
            }
            break;
        case NJD_CV_VN_NF:
            for (i = 0; i < count; i++, src += 7) {
                Uint32 word = ((const Uint32 *)src)[6];
                Float *e = out + (Sint32)(Sint16)word * 8, w = (Float)(Sint32)(word >> 16) * nj_tiny;
                Sint32 k;

                own_cnk_through(m, src, 1.0f, p);
                own_cnk_through(m, src + 3, 0.0f, n);
                if (part == 0) {
                    for (k = 0; k < 3; k++)
                        e[k] = p[k] * w, e[4 + k] = n[k] * w;
                    continue;
                }
                for (k = 0; k < 3; k++)
                    p[k] = fused(w, p[k], e[k]), n[k] = fused(w, n[k], e[4 + k]);
                if (part == 1) {
                    for (k = 0; k < 3; k++)
                        e[k] = p[k], e[4 + k] = n[k];
                    continue;
                }
                near += multi_finish(e, p, n, 0);
            }
            break;
        default:
            near = count;
            break;
        }
        nj_cnk_near += near;
        if (kind != NJD_CV_VN_NF || (head & 0xFF00) == 0x200)
            nj_cnk_total += count;
        list += size * 2 - 2;
    }
}

/* a multi-light corner's colours: textured, the lights' sum plus the material's term is what the texture's colour
   is added to (the offset), and that plus 1 what it is multiplied by; plain, the sum times the material's colour
   plus its term */
static inline void multi_colours(const RUN *r, RD_VTX *o, Float a, Float red, Float green, Float blue, int made)
{
    if (r->textured) {
        if (!made)
            a = a * r->mul[0], red = red + r->add[0], green = green + r->add[1], blue = blue + r->add[2];
        o->base = pack4(a, red + 1.0f, green + 1.0f, blue + 1.0f);
        o->offset = pack4(a, red, green, blue);
    } else {
        if (!made) {
            a = a * r->mul[0];
            red = red * r->mul[1] + r->add[0], green = green * r->mul[2] + r->add[1], blue = blue * r->mul[3] + r->add[2];
        }
        o->base = pack4(a, red, green, blue);
        o->offset = 0;
    }
}

static inline void multi_put(const RUN *r, const VTX *v)
{
    RD_VTX *o = own_cnk_corner();
    const Float *e = v->e;

    o->x = e[1], o->y = e[2], o->z = e[3], o->u = o->v = 0.0f;
    if (r->textured)
        o->u = (Float)v->uv[0] * r->uv_scale, o->v = (Float)v->uv[1] * r->uv_scale;
    multi_colours(r, o, e[4], e[5], e[6], e[7], 0);
}

/* a cut's corner: its colours are made already (c->r, g, b: a textured one's are what the texture multiplies, the
   offset 1 less) */
static void multi_put_cut(const RUN *r, const CUT *c)
{
    RD_VTX *o = own_cnk_corner();

    o->x = c->x, o->y = c->y, o->z = c->z, o->u = c->u, o->v = c->v;
    if (r->textured) {
        o->base = pack4(c->a, c->r, c->g, c->b);
        o->offset = pack4(c->a, c->r + -1.0f, c->g + -1.0f, c->b + -1.0f);
    } else {
        o->base = pack4(c->a, c->r, c->g, c->b);
        o->offset = 0;
    }
}

static inline int multi_front(const Float *e) { return !(1.0f > e[0]); }

/* the colours of a cut's corner from an entry's alpha and lights' sum (its own, or found along an edge) */
static void multi_cut_colours(const RUN *r, CUT *o, Float a, Float red, Float green, Float blue)
{
    o->a = a * r->mul[0];
    if (r->textured) {
        /* (the term put back as the arcade rebuilds it: less 1 and plus 1 again, in single precision) */
        o->r = red + (r->add[0] + 1.0f), o->g = green + (r->add[1] + 1.0f), o->b = blue + (r->add[2] + 1.0f);
    } else {
        o->r = fused(r->mul[1], red, r->add[0]), o->g = fused(r->mul[2], green, r->add[1]);
        o->b = fused(r->mul[3], blue, r->add[2]);
    }
}

/* the Easy cut for the multi-light entries: the depth is the entry's own, the colours go along the edge */
static void multi_cut(RUN *r, const VTX *tri)
{
    CUT out[4];
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, vx[3], vy[3], u[3], v[3], t;
    Sint32 i, prev = 2, n = 0;

    if (nj_flags & FLAG_NO_NEAR_CLIP)
        return;
    if (sides(tri[0].e + 1) & sides(tri[1].e + 1) & sides(tri[2].e + 1))
        return;
    memset(out, 0, sizeof out);
    for (i = 0; i < 3; i++) {
        const Float *e = tri[i].e;
        vx[i] = (e[1] - cx) * e[0];
        vy[i] = (e[2] - cy) * e[0];
        u[i] = v[i] = 0.0f;
        if (r->textured)
            u[i] = (Float)tri[i].uv[0] * r->uv_scale, v[i] = (Float)tri[i].uv[1] * r->uv_scale;
    }
    for (i = 0; i < 3; prev = i, i++) {
        const Float *p = tri[prev].e, *q = tri[i].e;

        if (!(p[0] > 1.0f) != !(q[0] > 1.0f)) {
            CUT *o = &out[n++];
            t = (1.0f + -p[0]) / (q[0] - p[0]);
            o->x = cx + fused(t, vx[i] - vx[prev], vx[prev]);
            o->y = cy + fused(t, vy[i] - vy[prev], vy[prev]);
            o->z = 1.0f;
            o->u = fused(t, u[i] - u[prev], u[prev]);
            o->v = fused(t, v[i] - v[prev], v[prev]);
            multi_cut_colours(r, o, fused(t, q[4] - p[4], p[4]), fused(t, q[5] - p[5], p[5]),
                              fused(t, q[6] - p[6], p[6]), fused(t, q[7] - p[7], p[7]));
        }
        if (q[0] > 1.0f) {
            CUT *o = &out[n++];
            o->x = q[1], o->y = q[2], o->z = q[3], o->u = u[i], o->v = v[i];
            multi_cut_colours(r, o, q[4], q[5], q[6], q[7]);
        }
    }
    if (r->flat) {                          /* one colour a face: the triangle's last corner's */
        const Float *c = tri[2].e;
        multi_cut_colours(r, &out[2], c[4], c[5], c[6], c[7]);
        out[3].a = out[2].a, out[3].r = out[2].r, out[3].g = out[2].g, out[3].b = out[2].b;
    }
    CUT_STRIP(r, out, n, multi_put_cut);
}

static const FORMAT multi_format = { 8, 1, multi_put, multi_front, multi_front, multi_cut };

/* the 2D routines' way to the draw state (own_prim.c's set_kind and begin: the library's colour mode), which the
   multi-light strips take: the control word's low bits (2 gouraud, 4 an offset colour, 8 textured, 0x10 colours as
   floats) */
const RD_STATE *own_cnk_state(Uint32 low, int seen_through)
{
    Uint32 kind = low | (seen_through ? 0x02100000 : 0x00080000), keep = nj_param[0] & 0xFDFFFF00;

    if (!(nj_flags & FLAG_SHADOW) && (!(nj_flags & FLAG_SHADOW_OPAQUE) || seen_through))
        nj_param[0] = keep | (kind & 0x0200007F);
    else
        nj_param[0] = keep | (kind & 0x020000FF) | 0x80;
    nj_param[2] = (nj_param[2] & 0xFFEFFFFF) | (kind & 0x00100000);
    nj_param[6] = kind;
    return ika_ta_own_state(nj_param[0], nj_param[1],
                            seen_through ? nj_param[2] : (nj_param[2] & 0x03EFFFFF) | 0x20000000, nj_param[3]);
}

static void multi_strips(Sint32 head, const Sint16 *p, Sint32 flags, Sint32 near, const Float *vbuf)
{
    Sint32 kind = head & 0xFF, attr, k;
    const Float *ambient = LIGHT_AMBIENT;
    RUN r;

    if (kind != NJD_CS && kind != NJD_CS_UVN && kind != NJD_CS_UVH)
        return;
    if (nj_flags & FLAG_CONSTANT_ATTR)
        head = (head & _nj_constant_attr_and_) | _nj_constant_attr_or_;
    attr = (Sint16)head >> 8;
    cnk_easy_both = attr & ((NJD_FST_UA | NJD_FST_DB) >> NJD_FST_SHIFT);
    if (nj_cnk_dq.on)                       /* fading: drawn seen through */
        attr |= NJD_FST_UA >> NJD_FST_SHIFT;
    _nj_flat_model_flag_ = attr & (NJD_FST_FL >> NJD_FST_SHIFT);
    memset(&r, 0, sizeof r);
    r.textured = kind != NJD_CS;
    r.flat = _nj_flat_model_flag_ != 0;
    r.uv_scale = kind == NJD_CS_UVN ? 1.0f / 256.0f : 1.0f / 1024.0f;
    /* the material: its ambient under the set's, unless the strips ignore ambient */
    for (k = 0; k < 3; k++)
        r.add[k] = attr & (NJD_FST_IA >> NJD_FST_SHIFT) ? 0.0f : nj_cnk_multi_ambient[1 + k] * ambient[k];
    r.mul[0] = nj_cnk_multi_diffuse[0];
    if (r.textured) {
        for (k = 0; k < 3; k++)
            r.add[k] = r.add[k] - 1.0f;     /* (the arcade takes 1 off the term here and adds it back at each corner) */
        r.state = own_cnk_state(0x18 | (attr & (NJD_FST_IS >> NJD_FST_SHIFT) ? 0 : 4) | (r.flat ? 0 : 2),
                                attr & (NJD_FST_UA >> NJD_FST_SHIFT));
        if (near == 0)
            strips_in_front(&r, p, flags, vbuf, cnk_easy_both ? KEEP_ON_SCREEN : KEEP_FACING, multi_format);
        else
            strips_near(&r, p, flags, vbuf, multi_format);
    } else {
        for (k = 1; k < 4; k++)
            r.mul[k] = nj_cnk_multi_diffuse[k];
        r.state = own_cnk_state(0x10 | (r.flat ? 0 : 2), attr & (NJD_FST_UA >> NJD_FST_SHIFT));
        if (near == 0)
            strips_in_front(&r, p, flags, vbuf, KEEP_EVERY, multi_format);
        else
            strips_near(&r, p, flags, vbuf, multi_format);
    }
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
        next = own_cnk_set_up(p, nj_cnk_multi_diffuse, nj_cnk_multi_ambient, 0, 0);
        if (next != 0) {
            p = next;
            continue;
        }
        size = (Uint16)p[1];
        if (near < nj_cnk_total)
            multi_strips(head, p + 3, p[2], near, vbuf);
        p += 2 + size;
    }
}

Sint32 njCnkEasyMultiDrawModel(NJS_CNK_MODEL *model)
{
    Float *vbuf = (Float *)_nj_vertex_buf_;

    if (own_cnk_quick < 0) {
        const char *e = getenv("IKA_OWN_QUICK");
#ifdef IKA_MISTER
        own_cnk_quick = !(e && atoi(e) == 0);
#else
        own_cnk_quick = e && atoi(e) != 0;
#endif
    }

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

void njCnkEasyMultiDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkEasyMultiDrawModel);
}

/* ---- for the decompiled files still in the build ---- */

/* the store-queue address that writes to an address: main memory's two halves through 0xE0 and 0xE1, the tile
   accelerator's through 0xE2 (what the SH-4's QACR registers are set to); the decompiled vertex lists write their
   buffer through it */
Uint32 njSqAddress(Uint32 addr)
{
    Uint32 page = addr >> 16 & 0x1FFF, low = addr & 0x00FFFFFF;

    if (page >= 0x1090)
        return addr;
    if (page >= 0x1000)
        return 0xE2000000 | low;
    if (page >= 0xC00 && page < 0xE00)
        return (page < 0xD00 ? 0xE0000000 : 0xE1000000) | low;
    return 0;
}

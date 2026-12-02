/* own_cnk.h: what the chunk-model files of the port's own library share (own_cnk.c: the Easy and the multi-light
   models; own_cnk_simple.c: the Simple ones) */
#ifndef OWN_CNK_H
#define OWN_CNK_H
#include <string.h>
#include "sdk.h"
#include "own_out.h"

/* the mode flags (njControl3D) this file reads */
#define FLAG_CONSTANT_MATERIAL  0x10
#define FLAG_OFFSET_MATERIAL    0x20
#define FLAG_DEPTH_QUEUE        0x40
#define FLAG_MODEL_CLIP         0x100
#define FLAG_SHADOW             0x400
#define FLAG_CONSTANT_ATTR      0x800
#define FLAG_SHADOW_OPAQUE      0x1000
#define FLAG_BLEND_OVERRIDE     0x8000
#define FLAG_NO_NEAR_CLIP       0x10000
#define FLAG_MIRROR             0x80000000u

#define FLAG_SIMPLE_NO_MATERIAL 0x200
#define FLAG_UV_SCROLL          0x20000

#define TEXTURE_BUMP 4
#define STRIP_MOST 1024

/* the decompiled library's state these files read (own_cnk.c says what each is) */
extern NJS_SCREEN _nj_screen_;
extern NJS_CLIP _nj_clip_;
extern void *_nj_vertex_buf_;
extern Int _nj_calc_vertex_, _nj_calc_polygon_, _nj_draw_polygon_;
extern Uint32 _nj_constant_attr_and_, _nj_constant_attr_or_, _nj_flat_model_flag_;
extern Float nj_tiny;

/* a model's vertices not in front of depth 1 and all of them; the polygon lists kept for a later model */
extern Sint32 nj_cnk_near, nj_cnk_total, nj_cnk_depth;
extern Sint16 *nj_cnk_cache[256];
typedef struct { Float near_z, far_z, scale; Sint32 on; } DEPTH_QUEUE;
extern DEPTH_QUEUE nj_cnk_dq;
extern unsigned own_cnk_bumps, own_cnk_undone;      /* met and not drawn: bump maps; kinds of chunk the game has none of */

static inline Uint32 word_of(Float f) { Uint32 u; memcpy(&u, &f, 4); return u; }
static inline Float float_of(Uint32 u) { Float f; memcpy(&f, &u, 4); return f; }

/* four products summed in double and rounded once */
static inline Float dot4(const Float *a, const Float *b)
{
    return (Float)((double)a[0] * b[0] + (double)a[1] * b[1] + (double)a[2] * b[2] + (double)a[3] * b[3]);
}

/* a * b + c, the product not rounded first */
static inline Float fused(Float a, Float b, Float c) { return (Float)((double)a * (double)b + (double)c); }

/* own_cnk.c's: a model's sphere against the view (1: none of it can show); an object tree walked, each model drawn */
Sint32 njCnkModelClip(NJS_CNK_MODEL *model);
void njCnkTransformObject(NJS_CNK_OBJECT *obj, Sint32 (*draw)(NJS_CNK_MODEL *));

/* a polygon list's chunk that is not strips (a blend, a texture, a material): done, and the list after it; NULL for
   a strip chunk. bumps: a bump map's six words may follow its texture chunk */
const Sint16 *own_cnk_set_up(const Sint16 *p, Float *diffuse, Float *ambient, Float *specular, int bumps);
/* the draw state for strips whose control word's low bits are `low` (2 gouraud, 4 an offset colour, 8 textured,
   0x10 colours as floats, 0x20 an intensity on the face colour), opaque or seen through */
const RD_STATE *own_cnk_state(Uint32 low, int seen_through);
/* the next corner of the strip being made, and the strip given to the renderer */
RD_VTX *own_cnk_corner(void);
void own_cnk_strip(const RD_STATE *state, int tested);
Uint32 own_cnk_between_colours(Float t, Uint32 p, Uint32 q);
/* the sum of a light set (nj_mat_a, nj_mat_b) at the view's point p with the normal n (its fourth 0) */
void own_cnk_lights(const Uint32 *set, const Float *p, const Float *n, Float *c);
Float own_cnk_fade(Float depth);
/* (x, y, z, w) through the matrix's first three rows, each sum in double and rounded once */
void own_cnk_through(const Float *m, const Float *p, Float w, Float *out);

#endif

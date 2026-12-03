/*
 * rd_list.h  The frame's lists, as the back ends read them
 */

#ifndef RD_LIST_H
#define RD_LIST_H

#include <string.h>

#include "rd.h"

#define RD_LISTS 3
#if defined(__3DS__) || defined(__PSP__)
/* the frame's triangles, the lists sharing them by their recent use, a full part growing into the rest: an Old
   3DS's heap has no room for each list's most at once, nor the PSP's for two frames of them (the game sends at most
   about 3800 a frame) */
#define RD_SHARED_POOL
#ifdef __3DS__
#define RD_POOL_TRIS 7168
#else
#define RD_POOL_TRIS 8192
#endif
#define RD_MAX_TRIS RD_POOL_TRIS
#else
#define RD_MAX_TRIS 32768
#define RD_POOL_TRIS (RD_LISTS * RD_MAX_TRIS)
#endif
#define RD_MAX_STATES 8192

typedef struct {
    uint16_t state;
    uint8_t share;      /* v[0] and v[1] as the list's triangle before: in bits 0-1 and 2-3, its corner + 1 (0: not known) */
    uint8_t stays;      /* 1: not culled by its area (its state culls nothing, or the area, summed as the back ends
                           sum it, is at least RD_CULL_VAL across and faces the drawn way); 0: not known */
    RD_VTX v[3];
} RD_TRI;

#define RD_SHARE(a, b) (((a) + 1) | ((b) + 1) << 2)

#ifdef __PSP__
/* with rd_items set (psp_render.c), runs of triangles kept in fewer bytes, each item looking like its first triangle:
   a quad whose fourth corner rd_quad_last makes from its first three, as one item, stays | RD_QUAD; a run of a
   strip's triangles, stays | RD_STRIP, its later corners in the slots after it, 3 to a slot, the first of those
   slots' state their count */
#define RD_QUAD 2
#define RD_STRIP 4
#define RD_ODD 8        /* the run's first triangle at an odd place in its strip */
extern int rd_items;

/* the corner after c, at a's x and u where a and b are level, else at its y and v */
static inline void rd_quad_last(const RD_VTX* a, const RD_VTX* b, const RD_VTX* c, RD_VTX* d) {
    *d = *c;
    if (a->y == b->y) {
        d->x = a->x;
        d->u = a->u;
    } else {
        d->y = a->y;
        d->v = a->v;
    }
}

/* the slots item t takes */
static inline int rd_slots(const RD_TRI* t) {
    return t->stays & RD_STRIP ? 1 + (t[1].state + 1) / 3 : 1;
}

/* the strip's corner k of run t, from its first triangle's on */
static inline const RD_VTX* rd_run_corner(const RD_TRI* t, int k) {
    if (k < 2) {
        return &t->v[t->stays & RD_ODD ? 1 - k : k];
    }
    if (k == 2) {
        return &t->v[2];
    }
    k -= 3;
    return &t[1 + k / 3].v[k % 3];
}
#endif

#ifdef __3DS__
/* a triangle's flags as the 3DS back end reads them: culled by its state, no pixel on the screen, its corners' 1/w
   the same bits, a share with the triangle before */
enum { RD_TRI_CULLED = 1, RD_TRI_UNSEEN = 2, RD_TRI_FLAT_Z = 4, RD_TRI_SHARES = 8 };

/* a triangle's nearest and farthest 1/w, state and flags, made as it is added, so that the back end's passes over
   them read 12 bytes a triangle, not the triangle; written whole, as an Old 3DS stores outside its cache a word at
   a time */
typedef struct {
    float lo, hi;
    uint16_t state;
    uint8_t flags;
    uint8_t pad;
} RD_TRI_INFO;

/* f < -1, on the float's bits: from -1's next down to -infinity, no NaN */
static inline int rd_below_m1(float f) {
    uint32_t b;
    memcpy(&b, &f, 4);
    return b - 0xBF800001u <= 0xFF800000u - 0xBF800001u;
}

/* f > c for a positive c, on the bits: from c's next up to infinity */
static inline int rd_above_c(float f, uint32_t c) {
    uint32_t b;
    memcpy(&b, &f, 4);
    return b - (c + 1) <= 0x7F800000u - (c + 1);
}

#define RD_BITS_641 0x44204000u     /* RD_WIDTH + 1.0f */
#define RD_BITS_481 0x43F08000u     /* RD_HEIGHT + 1.0f */

/* no corner on the screen's side of one of its edges: it has no pixel */
static inline int rd_unseen(const RD_VTX* a, const RD_VTX* b, const RD_VTX* c) {
    return (rd_below_m1(a->x) & rd_below_m1(b->x) & rd_below_m1(c->x)) |
           (rd_below_m1(a->y) & rd_below_m1(b->y) & rd_below_m1(c->y)) |
           (rd_above_c(a->x, RD_BITS_641) & rd_above_c(b->x, RD_BITS_641) & rd_above_c(c->x, RD_BITS_641)) |
           (rd_above_c(a->y, RD_BITS_481) & rd_above_c(b->y, RD_BITS_481) & rd_above_c(c->y, RD_BITS_481));
}

/* drawn in any order among others like it: tested against the depth and writing it, not blended. The 3DS's slices
   take their own parts of the depth buffer, so their order doesn't matter either */
static inline int rd_order_free(const RD_STATE* s) {
    return s->list != RD_TRANS && s->zwrite && s->depth != RD_NEVER && s->depth != RD_EQUAL && s->depth != RD_NOTEQUAL &&
           s->depth != RD_ALWAYS && s->src == RD_ONE && s->dst == RD_ZERO;
}

/* with rd_seen set: a state's texture is wanted, a triangle in it being opaque, punch-through or translucent with a
   pixel on the screen, or a group drawn in it */
extern int rd_seen;
#endif
#define RD_CULL_VAL 0.02    /* FPU_CULL_VAL, as libnaomi sets it: a smaller triangle is culled when its state culls */

#define RD_GPU_PUTS 128
#define RD_GPU_GROUPS 512

typedef struct {
    float m[16];
    float near_w;
} RD_GPU_PUT;

typedef struct {
    RD_GPU_GROUP g;
    uint16_t put, state;
    int at;                 /* its list's triangles before it */
} RD_GPU_DRAW;

#ifdef __3DS__
/* with rd_group_info set, a group's depths and list as it is added, so that the back end's first pass over the groups
   reads 24 bytes a group, not the group, its put and its state; written whole */
typedef struct {
    float wlo, whi, key;    /* the group's, its pass's key for a deep one drawn in two */
    float near_w;           /* its put's */
    int at;
    int16_t mesh;           /* -1 past 32767 */
    uint8_t list, free;     /* its state's list and rd_order_free */
} RD_GPU_INFO;

extern int rd_group_info;
#endif

/* What a back end's passes over the lists would find, kept as each triangle is added (rd.c's add_tri, while
   rd_feed_on): on the MiSTer a pass over a heavy frame's lists is megabytes read again from a slow memory, and
   rd_gl1 made three before it drew. The frame's 3D 1/w range, its flat values and its fogged range (rd_gl1's scan);
   each list's runs of one state with their largest 1/w (its near_first's key); and on the triangle itself, in its
   share's bits 4-7, the tests of its corners' places (unseen, far_tri, kept's). */
#define RD_F_SET 0x80           /* the three below are set for this triangle */
#define RD_F_UNSEEN 0x10        /* every corner past one side of the screen */
#define RD_F_FAR 0x20           /* a corner past 4096 */
#define RD_F_HUGE 0x40          /* a corner at 2^62 or past: its area may not be finite */
typedef struct {
    int first;                  /* the run's first triangle in its list */
    uint32_t zmax;              /* its corners' largest 1/w, on its bits */
} RD_RUN;
typedef struct {
    int on;                     /* kept for this frame (rd_feed_on when it began) */
    uint32_t lo, hi;            /* the triangles that are not flat: their 1/w range on its bits, one with a corner far
                                   off the screen by its part on the screen */
    uint32_t fog_lo[2], fog_hi[2];  /* the usable corners' 1/w of the triangles whose state's fog is RD_FOG_TABLE [0]
                                       and RD_FOG_TABLE2 [1] */
    uint32_t* flats;            /* the flat triangles' usable 1/w, as they came (one the same as the one before left out) */
    int nflats, maxflats;
    uint32_t last_flat;
    RD_RUN* runs[RD_LISTS];
    int nruns[RD_LISTS], maxruns[RD_LISTS], last_state[RD_LISTS];
} RD_FEED;
extern int rd_feed_on;          /* rd.c: set by the back end that reads it (rd_gl1's "feed") */

/* Strips kept as strips (rd.c, while rd_strips_on; rd_gl1's "strips"): a strip's corners once each in the frame's
   corner pool, where the lists' triangles hold three whole corners each (a strip of n corners is n - 2 triangles: 88
   bytes a triangle against 28 a corner), and the back end makes each corner once. A frame is one or the other: with
   strips, a quad is a strip of four, and the lists' triangles are empty. The feed's runs are then runs of strips. */
#define RD_S_UNSEEN 0x01        /* every corner past one side of the screen: none of it is drawn */
#define RD_S_EDGE 0x02          /* some corner past a side: a triangle of it may be wholly off the screen */
#define RD_S_FAR 0x04           /* a corner past 4096 */
#define RD_S_HUGE 0x08          /* a corner at 2^62 or past */
#define RD_S_BADZ 0x10          /* a corner's 1/w not above 0 and below 1e30 */
#define RD_S_ZSAME 0x20         /* every corner the same 1/w (a sprite, a level piece) */
#define RD_S_OFFSET 0x40        /* some corner's offset colour is not 0 */
#define RD_S_SOLIDA 0x80        /* every corner's base colour has the alpha FF */
#define RD_S_PUT 0x100          /* the back end's: drawn already this frame (rd_gl1's cut-outs) */
#define RD_S_GV 0x200           /* its corners are made for the GL already (the frame's gv), its triangles indices (dix) */
#define RD_S_TESTED 0x800       /* its maker tested its triangles (facing, size, on the screen): all are drawn */
#define RD_S_FOGGED 0x400       /* the back end's: its corners' fog coordinates are this frame's */
#define RD_S_UVMAP 0x1000       /* the back end's: its corners' u and v are in its sheet's tile (rd_gl1's "sheets") */

/* A corner as the GL takes it (rd_gl1's vertex), made when the strip comes, for the states the back end says so
   (rd_state_kind): x and y times w, z 1, w (the back end's projection matrix makes the depth from z and w, so a
   corner needs nothing of the frame's that is known only at its end), the colour's bytes, the offset colour's for
   the second draw; s is w until the back end makes the frame's fog coordinate of it. The strip's triangles that are
   drawn (not culled, not wholly off the screen) are indices into the frame's corners, in dix; those of them with an
   offset colour also in dgix. The back end then draws a run of strips with no more than the calls. */
typedef struct {
    float x, y, z, w;
    float u, v;
    uint32_t rgba;
    uint32_t off;
    float s, t;
} RD_GV;
#define RD_K_DIRECT 1           /* a state's kind: its strips' corners made for the GL as they come */
#define RD_K_GLOW 2             /* with their offset colours, and the indices of the triangles that have one */
#define RD_K_ALPHA1 4           /* only its strips whose corners are all opaque (a translucent state's cut-outs) */
extern int (*rd_state_kind)(const RD_STATE* s);
typedef struct {
    int first;                  /* its first corner in the pool */
    uint16_t n;                 /* its corners, 3 or more */
    uint16_t state;
    uint16_t flags;             /* RD_S_ */
    uint16_t pad;
    int ifirst, icount;         /* RD_S_GV: its triangles' indices in the frame's dix */
    int gfirst, gcount;         /* and those with an offset colour in dgix */
} RD_STRIP;
extern int rd_strips_on;

typedef struct {
    RD_TRI* tris[RD_LISTS];     /* each list's part of pool, set by rd_begin_frame */
    int ntris[RD_LISTS];
    int room[RD_LISTS];         /* its part's size */
    RD_STATE states[RD_MAX_STATES];
    int nstates;
    RD_VTX background[3];   /* its corners: top left, top right, bottom left */
    RD_GPU_PUT puts[RD_GPU_PUTS];
    int nputs;
    RD_GPU_DRAW groups[RD_GPU_GROUPS];
    int ngroups;
    RD_FEED feed;
    int by_strips;              /* this frame's lists are strips (rd_strips_on when it began) */
    RD_STRIP* strips[RD_LISTS];
    int nstrips[RD_LISTS], maxstrips[RD_LISTS];
    RD_VTX* corners;            /* the strips' corners */
    int ncorners, maxcorners;
    int dropped_strips;         /* strips with no room to be kept (not drawn) */
    RD_GV* gv;                  /* the corners made for the GL (RD_S_GV strips') */
    int ngv, maxgv;
    uint32_t *dix, *dgix;       /* their triangles' indices; those with an offset colour */
    int ndix, maxdix, ndgix, maxdgix;
    uint8_t kind[RD_MAX_STATES];    /* each state's rd_state_kind */
    uint8_t uvwide[RD_MAX_STATES];  /* a corner of the state's u or v outside -0.25 to 1.25 this frame (rd_gl1's
                                       "sheets" draw a texture from a tile with a border of half its size: past it, not) */
    RD_TRI pool[RD_POOL_TRIS];
#ifdef RD_SHARED_POOL
    int dropped;                    /* triangles past a full pool */
    int moved;                      /* times the parts were laid out again for a full one */
#endif
#ifdef __3DS__
    RD_TRI_INFO* info[RD_LISTS];   /* in step with tris */
    RD_TRI_INFO info_pool[RD_POOL_TRIS];
    uint8_t seen[RD_MAX_STATES];    /* with rd_seen, by state */
    RD_GPU_INFO ginfo[RD_GPU_GROUPS];   /* with rd_group_info, by group */
#endif
} RD_FRAME;

extern RD_FRAME* rd_frame;   /* the one the game fills: a back end may give it another */

/* memcmp(a, b, sizeof *a) == 0, a word at a time without the call */
static inline int rd_same_state(const RD_STATE* a, const RD_STATE* b) {
    uint32_t d = 0, x, y;
    int i;
#pragma GCC unroll 8
    for (i = 0; i < (int)(sizeof *a / 4); i++) {
        memcpy(&x, (const char*)a + 4 * i, 4);
        memcpy(&y, (const char*)b + 4 * i, 4);
        d |= x ^ y;
    }
    return d == 0;
}

typedef struct {
    float table[128];       /* 0 to 1, in steps of 1/255 as the registers hold them */
    uint32_t color;
    float density;
} RD_FOG;

extern RD_FOG rd_fog;

/* the quality words rd_quality last took, each 1 when given; a back end does what it can of them */
typedef struct {
    uint8_t half, fast, nofog, nosort, lite;
} RD_QUALITY;

extern RD_QUALITY rd_q;

#endif

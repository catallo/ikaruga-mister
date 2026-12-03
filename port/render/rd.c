/*
 * rd.c  The frame's triangles, gathered by list for a back end
 */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "host_cache.h"
#include "rd.h"
#include "rd_list.h"

uint32_t rd_palette[1024];
uint32_t rd_palette_serial;

static RD_FRAME first_frame;
RD_FRAME* rd_frame = &first_frame;
static RD_FRAME* second_frame;

/* the frame made next put in the other of two (a front end that draws one on a thread of its own while the game makes
   the next): rd_begin_frame then starts it. 0 when there is no room for the second */
int rd_frame_flip(void) {
    if (second_frame == NULL && (second_frame = calloc(1, sizeof *second_frame)) == NULL) {
        return 0;
    }
    rd_frame = rd_frame == &first_frame ? second_frame : &first_frame;
    return 1;
}
RD_QUALITY rd_q;

void rd_quality(const char* words) {
    rd_q.half = words != NULL && strstr(words, "half") != NULL;
    rd_q.fast = words != NULL && strstr(words, "fast") != NULL;
    rd_q.nofog = words != NULL && strstr(words, "nofog") != NULL;
    rd_q.nosort = words != NULL && strstr(words, "nosort") != NULL;
    rd_q.lite = words != NULL && strstr(words, "lite") != NULL;
}

#ifdef RD_SHARED_POOL
/* each list's part of the pool: its share of their recent most, each with a quarter more and 512 over. A list that
   ran out with the pool full is taken to want twice its part. Its most falls by a 64th a frame */
static void share_pool(RD_FRAME* f) {
    static int most[RD_LISTS];
    int want[RD_LISTS], i, sum = 0, at = 0;
    for (i = 0; i < RD_LISTS; i++) {
        int n = f->room[i] > 0 && f->ntris[i] >= f->room[i] ? f->room[i] * 2 : f->ntris[i];
        most[i] = n > most[i] - most[i] / 64 ? n : most[i] - most[i] / 64;
        want[i] = most[i] + most[i] / 4 + 512;
        sum += want[i];
    }
    for (i = 0; i < RD_LISTS; i++) {
        int room = (int)((int64_t)RD_POOL_TRIS * want[i] / sum);
        f->tris[i] = &f->pool[at];
#ifdef __3DS__
        f->info[i] = &f->info_pool[at];
#endif
        f->room[i] = room;
        at += room;
    }
    f->dropped = 0;
    f->moved = 0;
}

/* a list's part full: the parts laid out again, each keeping its triangles, the list given half of the pool's unused
   rest and the others the other half. 0 when none is left */
static int grow_part(RD_FRAME* f, int list) {
    int start[RD_LISTS], room[RD_LISTS], i, used = 0, spare, mine, at = 0;
    for (i = 0; i < RD_LISTS; i++) {
        used += f->ntris[i];
    }
    spare = RD_POOL_TRIS - used;
    if (spare <= 0) {
        return 0;
    }
    mine = (spare + 1) / 2;
    for (i = 0; i < RD_LISTS; i++) {
        room[i] = f->ntris[i] + (i == list ? mine : (spare - mine) / (RD_LISTS - 1));
        start[i] = at;
        at += room[i];
    }
    room[RD_LISTS - 1] += RD_POOL_TRIS - at;
    /* those moving up from the last, then those moving down from the first: none lands on one not yet moved */
    for (i = RD_LISTS - 1; i >= 0; i--) {
        if (&f->pool[start[i]] > f->tris[i]) {
            memmove(&f->pool[start[i]], f->tris[i], (size_t)f->ntris[i] * sizeof(RD_TRI));
#ifdef __3DS__
            memmove(&f->info_pool[start[i]], f->info[i], (size_t)f->ntris[i] * sizeof(RD_TRI_INFO));
#endif
        }
    }
    for (i = 0; i < RD_LISTS; i++) {
        if (&f->pool[start[i]] < f->tris[i]) {
            memmove(&f->pool[start[i]], f->tris[i], (size_t)f->ntris[i] * sizeof(RD_TRI));
#ifdef __3DS__
            memmove(&f->info_pool[start[i]], f->info[i], (size_t)f->ntris[i] * sizeof(RD_TRI_INFO));
#endif
        }
        f->tris[i] = &f->pool[start[i]];
#ifdef __3DS__
        f->info[i] = &f->info_pool[start[i]];
#endif
        f->room[i] = room[i];
    }
    f->moved++;
    return 1;
}
#endif

static void feed_begin(RD_FRAME* fr);

void rd_begin_frame(void) {
    int i;
#ifdef RD_SHARED_POOL
    share_pool(rd_frame);
#else
    for (i = 0; i < RD_LISTS; i++) {
        rd_frame->tris[i] = &rd_frame->pool[i * RD_MAX_TRIS];
        rd_frame->room[i] = RD_MAX_TRIS;
    }
#endif
    for (i = 0; i < RD_LISTS; i++) {
        rd_frame->ntris[i] = 0;
    }
    rd_frame->nstates = 0;
    rd_frame->nputs = 0;
    rd_frame->ngroups = 0;
    feed_begin(rd_frame);
#ifdef __PSP__
    rd_zrange_begin();
    rd_parts_begin();
#endif
}

RD_FOG rd_fog;

void rd_background_plane(const RD_VTX* v) {
    memcpy(rd_frame->background, v, sizeof rd_frame->background);
}

void rd_background(uint32_t argb) {
    RD_VTX v[3];
    memset(v, 0, sizeof v);
    v[1].x = RD_WIDTH;
    v[2].y = RD_HEIGHT;
    v[0].base = v[1].base = v[2].base = argb;
    rd_background_plane(v);
}

/* the fog registers keep their values from frame to frame */
void rd_fog_table(const float* table) {
    int i;
    for (i = 0; i < 128; i++) {
        float f = table[i];
        rd_fog.table[i] = (float)(int)((f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f) * 255.0f + 0.5f) / 255.0f;
    }
}

void rd_fog_color(uint32_t argb) {
    rd_fog.color = argb;
}

void rd_fog_density(uint32_t reg) {
    rd_fog.density = (float)(reg >> 8 & 255) / 128.0f * ldexpf(1.0f, (int8_t)(reg & 255));
}

/* the frame's copy of s: the last one again when it is the same */
static __attribute__((section(".text.nlhot"))) int add_state(const RD_STATE* s) {
    if (rd_frame->nstates > 0 && rd_same_state(&rd_frame->states[rd_frame->nstates - 1], s)) {
        return rd_frame->nstates - 1;
    }
    if (rd_frame->nstates == RD_MAX_STATES) {
        return -1;
    }
    rd_frame->states[rd_frame->nstates] = *s;
#ifdef __3DS__
    rd_frame->seen[rd_frame->nstates] = 0;
#endif
    rd_frame->kind[rd_frame->nstates] = (uint8_t)(rd_frame->by_strips && rd_state_kind != NULL ? rd_state_kind(s) : 0);
    rd_frame->uvwide[rd_frame->nstates] = 0;
    return rd_frame->nstates++;
}

/* ---- the feed (rd_list.h's RD_FEED): rd_gl1's tests, on a triangle as it is added ---- */

int rd_feed_on;

static uint32_t feed_bits(float x) {
    uint32_t u;
    memcpy(&u, &x, sizeof u);
    return u;
}

/* rd_gl1's usable_b: above 0 and below 1e30 */
static int feed_usable(uint32_t u) {
    return u - 1u < 0x7149F2CAu - 1u;
}

/* its below_m1 and above (a corner past a side of the screen by more than a pixel) */
static int feed_below_m1(uint32_t b) {
    return b - 0xBF800001u <= 0xFF800000u - 0xBF800001u;
}

static int feed_above(uint32_t b, uint32_t c) {
    return b - (c + 1) <= 0x7F800000u - (c + 1);
}

#define FEED_ZCUT 64.0f     /* its ZCUT */

/* its far_off (a corner more than ZCUT past the screen, or not a number), on the corners' bits: a float comparison
   stalls the A9, and this is asked of every triangle. x < -64: the sign with more than 64's bits; x > lim: no sign
   and more than lim's bits (an infinity and a NaN are past both ways, as the comparisons' "not inside" had them) */
static int feed_out(uint32_t u, uint32_t lim) {
    return u > 0xC2800000u || u - (lim + 1) <= 0x7FFFFFFFu - (lim + 1);
}

static int feed_far_off(const RD_TRI* t) {
    int k, far = 0;
    for (k = 0; k < 3; k++) {
        far |= feed_out(feed_bits(t->v[k].x), 0x44300000u) | feed_out(feed_bits(t->v[k].y), 0x44080000u);  /* 704, 544 */
    }
    return far;
}

/* its screen_z */
static int feed_screen_z(const RD_TRI* t, float* lo, float* hi) {
    const RD_VTX *a = &t->v[0], *b = &t->v[1], *c = &t->v[2];
    float bx = b->x - a->x, by = b->y - a->y, cx = c->x - a->x, cy = c->y - a->y, bz = b->z - a->z, cz = c->z - a->z;
    float d = bx * cy - cx * by, kx, ky, z0, x0, x1, y0, y1, z;
    *lo = a->z < b->z ? a->z : b->z;
    *lo = c->z < *lo ? c->z : *lo;
    *hi = a->z > b->z ? a->z : b->z;
    *hi = c->z > *hi ? c->z : *hi;
    if (fabsf(d) > 1e-3f) {
        kx = (bz * cy - cz * by) / d;
        ky = (cz * bx - bz * cx) / d;
        z0 = a->z - kx * a->x - ky * a->y;
        x0 = kx * -FEED_ZCUT, x1 = kx * (RD_WIDTH + FEED_ZCUT);
        y0 = ky * -FEED_ZCUT, y1 = ky * (RD_HEIGHT + FEED_ZCUT);
        z = z0 + (kx < 0.0f ? x1 : x0) + (ky < 0.0f ? y1 : y0);
        *lo = z > *lo ? z : *lo;
        z = z0 + (kx < 0.0f ? x0 : x1) + (ky < 0.0f ? y0 : y1);
        *hi = z < *hi ? z : *hi;
        return *lo <= *hi;
    }
    return 1;
}

static void feed_begin(RD_FRAME* fr) {
    RD_FEED* f = &fr->feed;
    int i;
    f->on = rd_feed_on;
    fr->by_strips = rd_strips_on && rd_feed_on;
    fr->ncorners = 0;
    fr->ngv = fr->ndix = fr->ndgix = 0;
    for (i = 0; i < RD_LISTS; i++) {
        fr->nstrips[i] = 0;
    }
    f->lo = 0xFFFFFFFFu, f->hi = 0;
    f->fog_lo[0] = f->fog_lo[1] = 0xFFFFFFFFu;
    f->fog_hi[0] = f->fog_hi[1] = 0;
    f->nflats = 0;
    f->last_flat = 0;
    for (i = 0; i < RD_LISTS; i++) {
        f->nruns[i] = 0;
    }
}

#define FEED_RANGE(lo, hi, u) ((lo) = (u) < (lo) ? (u) : (lo), (hi) = (u) > (hi) ? (u) : (hi))

/* triangle `index` of `list`, just written */
static void feed_tri(int list, int state, RD_TRI* t, int index) {
    RD_FEED* f = &rd_frame->feed;
    uint32_t a = feed_bits(t->v[0].z), b = feed_bits(t->v[1].z), c = feed_bits(t->v[2].z), m;
    uint32_t ua = feed_usable(a), ub = feed_usable(b), uc = feed_usable(c);
    int fog = rd_frame->states[state].fog;
    /* its run */
    if (f->nruns[list] == 0 || f->last_state[list] != state) {
        if (f->nruns[list] == f->maxruns[list]) {
            int n = f->maxruns[list] ? f->maxruns[list] * 2 : 1024;
            RD_RUN* p = realloc(f->runs[list], (size_t)n * sizeof *p);
            if (p == NULL) {
                f->on = 0;      /* not kept this frame: the back end makes its passes */
                return;
            }
            f->runs[list] = p, f->maxruns[list] = n;
        }
        f->runs[list][f->nruns[list]].first = index;
        f->runs[list][f->nruns[list]++].zmax = 0;
        f->last_state[list] = state;
    }
    m = a > b ? a : b;
    m = c > m ? c : m;
    if (m > f->runs[list][f->nruns[list] - 1].zmax) {
        f->runs[list][f->nruns[list] - 1].zmax = m;
    }
    /* its corners' places */
    {
        uint32_t x0 = feed_bits(t->v[0].x), x1 = feed_bits(t->v[1].x), x2 = feed_bits(t->v[2].x);
        uint32_t y0 = feed_bits(t->v[0].y), y1 = feed_bits(t->v[1].y), y2 = feed_bits(t->v[2].y);
        uint32_t big = x0 & 0x7FFFFFFFu, v;
        int flags = RD_F_SET;
        v = x1 & 0x7FFFFFFFu, big = v > big ? v : big;
        v = x2 & 0x7FFFFFFFu, big = v > big ? v : big;
        v = y0 & 0x7FFFFFFFu, big = v > big ? v : big;
        v = y1 & 0x7FFFFFFFu, big = v > big ? v : big;
        v = y2 & 0x7FFFFFFFu, big = v > big ? v : big;
        if ((feed_below_m1(x0) & feed_below_m1(x1) & feed_below_m1(x2)) | (feed_below_m1(y0) & feed_below_m1(y1) & feed_below_m1(y2)) |
            (feed_above(x0, 0x44204000u) & feed_above(x1, 0x44204000u) & feed_above(x2, 0x44204000u)) |
            (feed_above(y0, 0x43F08000u) & feed_above(y1, 0x43F08000u) & feed_above(y2, 0x43F08000u))) {
            flags |= RD_F_UNSEEN;
        }
        if (big > 0x45800000u) {
            flags |= RD_F_FAR;
        }
        if (!(big < 0x5E800000u)) {
            flags |= RD_F_HUGE;
        }
        t->share = (uint8_t)((t->share & 0x0F) | flags);
    }
    /* the frame's 1/w: rd_gl1's scan */
    if (a != b || b != c) {
        if (feed_far_off(t)) {
            float zl, zh;
            if (feed_screen_z(t, &zl, &zh)) {
                uint32_t bl = feed_bits(zl), bh = feed_bits(zh);
                if (feed_usable(bl)) {
                    FEED_RANGE(f->lo, f->hi, bl);
                }
                if (feed_usable(bh)) {
                    FEED_RANGE(f->lo, f->hi, bh);
                }
            }
        } else {
            if (ua) {
                FEED_RANGE(f->lo, f->hi, a);
            }
            if (ub) {
                FEED_RANGE(f->lo, f->hi, b);
            }
            if (uc) {
                FEED_RANGE(f->lo, f->hi, c);
            }
        }
    } else if (ua && a != f->last_flat) {
        if (f->nflats == f->maxflats) {
            int n = f->maxflats ? f->maxflats * 2 : 1024;
            uint32_t* p = realloc(f->flats, (size_t)n * sizeof *p);
            if (p == NULL) {
                f->on = 0;
                return;
            }
            f->flats = p, f->maxflats = n;
        }
        f->flats[f->nflats++] = a;
        f->last_flat = a;
    }
    if (fog == RD_FOG_TABLE || fog == RD_FOG_TABLE2) {
        int k = fog == RD_FOG_TABLE2;
        if (ua) {
            FEED_RANGE(f->fog_lo[k], f->fog_hi[k], a);
        }
        if (ub) {
            FEED_RANGE(f->fog_lo[k], f->fog_hi[k], b);
        }
        if (uc) {
            FEED_RANGE(f->fog_lo[k], f->fog_hi[k], c);
        }
    }
}

/* ---- strips kept as strips (rd_list.h's RD_STRIP) ---- */

int rd_strips_on;
int rd_strip_tested;        /* set around rd_strip by a front end whose strip's triangles are all to be drawn (RD_S_TESTED) */
int (*rd_state_kind)(const RD_STATE* s);
int rd_direct_test;     /* a test's: 1 no strip with a corner far off the screen made direct, 2 none past any edge */
/* rd_uvwide_on: uvwide wanted (rd_gl1's "sheets", the one that reads it). Off, its four float comparisons a corner are
   not made: the Cortex-A9 stalls on each, and strip_store asks them of every corner */
int rd_uvwide_on;

/* a corner's u and v within -0.25 to 1.25, on the floats' bits (not a number: not within, as the comparisons had it):
   up to 1.25's bits with no sign, or with the sign up to 0.25's */
static uint32_t uv_in(float u, float v) {
    uint32_t a, b;
    memcpy(&a, &u, sizeof a);
    memcpy(&b, &v, sizeof b);
    return ((a <= 0x3FA00000u) | (a - 0x80000000u <= 0x3E800000u)) & ((b <= 0x3FA00000u) | (b - 0x80000000u <= 0x3E800000u));
}

static int feed_grow(void** p, int* room, int want, size_t size, int first) {
    if (want > *room) {
        int m = *room ? *room * 2 : first;
        void* q;
        while (m < want) {
            m *= 2;
        }
        q = realloc(*p, (size_t)m * size);
        if (q == NULL) {
            return 0;
        }
        *p = q, *room = m;
    }
    return 1;
}

/* a triangle's area's tests on its bits, as rd_gl1's strip_culled: 1 when it is not drawn */
static int feed_culled(int cull, const RD_VTX* a, const RD_VTX* b, const RD_VTX* c) {
    float d = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
    uint32_t u = feed_bits(d), mag = u & 0x7FFFFFFFu;
    if (cull == 0) {
        return mag == 0 || mag > 0x7F800000u;
    }
    if (cull >= 2 && mag != 0 && mag <= 0x7F800000u && (cull == 2) == (u >> 31 != 0)) {
        return 1;
    }
    return !(mag >= 0x3CA3D70Au && mag <= 0x7F800000u);
}

static int feed_tri_unseen(const RD_VTX* a, const RD_VTX* b, const RD_VTX* c) {
    uint32_t x0 = feed_bits(a->x), x1 = feed_bits(b->x), x2 = feed_bits(c->x);
    uint32_t y0 = feed_bits(a->y), y1 = feed_bits(b->y), y2 = feed_bits(c->y);
    return (feed_below_m1(x0) & feed_below_m1(x1) & feed_below_m1(x2)) | (feed_below_m1(y0) & feed_below_m1(y1) & feed_below_m1(y2)) |
           (feed_above(x0, 0x44204000u) & feed_above(x1, 0x44204000u) & feed_above(x2, 0x44204000u)) |
           (feed_above(y0, 0x43F08000u) & feed_above(y1, 0x43F08000u) & feed_above(y2, 0x43F08000u));
}

static uint32_t feed_rgba(uint32_t c) {     /* rd_gl1's argb_to_rgba: the bytes R G B A in memory */
    return (c & 0xFF00FF00u) | (c >> 16 & 255) | (c & 255) << 16;
}

/* a far-off strip's part of the frame's 1/w range, a triangle at a time as feed_tri has it */
static void feed_range_tri(RD_FEED* f, const RD_VTX* va, const RD_VTX* vb, const RD_VTX* vc) {
    RD_TRI t;
    uint32_t a = feed_bits(va->z), b = feed_bits(vb->z), c = feed_bits(vc->z);
    t.v[0] = *va, t.v[1] = *vb, t.v[2] = *vc;
    if (a == b && b == c) {
        return;         /* (a level triangle in a strip that is not: left to the range of the others) */
    }
    if (feed_far_off(&t)) {
        float zl, zh;
        if (feed_screen_z(&t, &zl, &zh)) {
            uint32_t bl = feed_bits(zl), bh = feed_bits(zh);
            if (feed_usable(bl)) {
                FEED_RANGE(f->lo, f->hi, bl);
            }
            if (feed_usable(bh)) {
                FEED_RANGE(f->lo, f->hi, bh);
            }
        }
    } else {
        if (feed_usable(a)) {
            FEED_RANGE(f->lo, f->hi, a);
        }
        if (feed_usable(b)) {
            FEED_RANGE(f->lo, f->hi, b);
        }
        if (feed_usable(c)) {
            FEED_RANGE(f->lo, f->hi, c);
        }
    }
}

/* the strip's corners into the pool, its record into its list, and the feed's ranges and runs from its corners
   (feed_tri's, a corner at a time). 0 when there was no room: the frame goes on by triangles from the next */
static int strip_store(const RD_STATE* s, int st, const RD_VTX* v, int n) {
    RD_FRAME* fr = rd_frame;
    RD_FEED* f = &fr->feed;
    RD_STRIP* r;
    int list = s->list, k, flags = rd_strip_tested ? RD_S_TESTED : 0, faroff = 0, kind, direct, kept = 0;
    const uint8_t* keep_of = NULL;
    int fog = s->fog == RD_FOG_TABLE ? 0 : s->fog == RD_FOG_TABLE2 ? 1 : -1;
    uint32_t zmax = 0, big = 0, z0 = feed_bits(v[0].z), off = 0, alpha = 0xFF000000u;
    int xlo = 1, xhi = 1, ylo = 1, yhi = 1, zsame = 1, zbad = 0, uvwide = 0;
    if (fr->ncorners + n > fr->maxcorners) {
        int m = fr->maxcorners ? fr->maxcorners * 2 : 32768;
        RD_VTX* p;
        while (m < fr->ncorners + n) {
            m *= 2;
        }
        p = realloc(fr->corners, (size_t)m * sizeof *p);
        if (p == NULL) {
            return 0;
        }
        fr->corners = p, fr->maxcorners = m;
    }
    if (fr->nstrips[list] == fr->maxstrips[list]) {
        int m = fr->maxstrips[list] ? fr->maxstrips[list] * 2 : 4096;
        RD_STRIP* p = realloc(fr->strips[list], (size_t)m * sizeof *p);
        if (p == NULL) {
            return 0;
        }
        fr->strips[list] = p, fr->maxstrips[list] = m;
    }
    for (k = 0; k < n; k++) {
        uint32_t x = feed_bits(v[k].x), y = feed_bits(v[k].y), z = feed_bits(v[k].z), m;
        int lo_x = feed_below_m1(x), hi_x = feed_above(x, 0x44204000u), lo_y = feed_below_m1(y), hi_y = feed_above(y, 0x43F08000u);
        xlo &= lo_x, xhi &= hi_x, ylo &= lo_y, yhi &= hi_y;
        flags |= (lo_x | hi_x | lo_y | hi_y) ? RD_S_EDGE : 0;
        faroff |= feed_out(x, 0x44300000u) | feed_out(y, 0x44080000u);
        m = x & 0x7FFFFFFFu, big = m > big ? m : big;
        m = y & 0x7FFFFFFFu, big = m > big ? m : big;
        zmax = z > zmax ? z : zmax;
        zsame &= z == z0;
        zbad |= !feed_usable(z);
        off |= v[k].offset & 0xFFFFFFu;
        alpha &= v[k].base;
    }
    if (rd_uvwide_on) {
        for (k = 0; k < n; k++) {
            uvwide |= !uv_in(v[k].u, v[k].v);
        }
    }
    if (uvwide) {
        fr->uvwide[st] = 1;
    }
    if (alpha == 0xFF000000u) {
        flags |= RD_S_SOLIDA;
    }
    if (xlo | xhi | ylo | yhi) {
        flags |= RD_S_UNSEEN;
    }
    if (big > 0x45800000u) {
        flags |= RD_S_FAR;
    }
    if (!(big < 0x5E800000u)) {
        flags |= RD_S_HUGE;
    }
    if (zbad) {
        flags |= RD_S_BADZ;
    }
    if (off) {
        flags |= RD_S_OFFSET;
    }
    if (flags & RD_S_UNSEEN) {
        return 1;               /* none of it is on the screen: not kept */
    }
    kind = fr->kind[st];
    direct = (kind & RD_K_DIRECT) && !(flags & (RD_S_FAR | RD_S_HUGE)) && !zbad && !zsame &&
             !(rd_direct_test & 1 && faroff) && !(rd_direct_test & 2 && (flags & RD_S_EDGE)) &&
             (!(kind & RD_K_ALPHA1) || !s->use_alpha || alpha == 0xFF000000u);
    if (direct) {
        /* its triangles that are drawn: none, and it is not kept */
        static uint8_t* keep;
        static int keep_room;
        if (!feed_grow((void**)&keep, &keep_room, n, 1, 256)) {
            return 0;
        }
        for (k = 2; k < n; k++) {
            const RD_VTX *a = k & 1 ? &v[k - 1] : &v[k - 2], *b = k & 1 ? &v[k - 2] : &v[k - 1];
            keep[k] = !feed_culled(s->cull, a, b, &v[k]) && !((flags & RD_S_EDGE) && feed_tri_unseen(a, b, &v[k]));
            kept += keep[k];
        }
        if (kept == 0) {
            return 1;
        }
        if (!feed_grow((void**)&fr->gv, &fr->maxgv, fr->ngv + n, sizeof *fr->gv, 32768) ||
            !feed_grow((void**)&fr->dix, &fr->maxdix, fr->ndix + 3 * kept, sizeof *fr->dix, 65536) ||
            !feed_grow((void**)&fr->dgix, &fr->maxdgix, fr->ndgix + 3 * kept, sizeof *fr->dgix, 65536)) {
            return 0;
        }
        keep_of = keep;
    }
    if (f->nruns[list] == 0 || f->last_state[list] != st) {
        if (f->nruns[list] == f->maxruns[list]) {
            int m = f->maxruns[list] ? f->maxruns[list] * 2 : 1024;
            RD_RUN* p = realloc(f->runs[list], (size_t)m * sizeof *p);
            if (p == NULL) {
                return 0;
            }
            f->runs[list] = p, f->maxruns[list] = m;
        }
        f->runs[list][f->nruns[list]].first = fr->nstrips[list];
        f->runs[list][f->nruns[list]++].zmax = 0;
        f->last_state[list] = st;
    }
    if (zmax > f->runs[list][f->nruns[list] - 1].zmax) {
        f->runs[list][f->nruns[list] - 1].zmax = zmax;
    }
    /* the frame's 1/w */
    if (zsame) {
        flags |= RD_S_ZSAME;
        if (feed_usable(z0) && z0 != f->last_flat) {
            if (f->nflats == f->maxflats) {
                int m = f->maxflats ? f->maxflats * 2 : 1024;
                uint32_t* p = realloc(f->flats, (size_t)m * sizeof *p);
                if (p == NULL) {
                    return 0;
                }
                f->flats = p, f->maxflats = m;
            }
            f->flats[f->nflats++] = z0;
            f->last_flat = z0;
        }
    } else if (faroff) {
        for (k = 2; k < n; k++) {
            feed_range_tri(f, k & 1 ? &v[k - 1] : &v[k - 2], k & 1 ? &v[k - 2] : &v[k - 1], &v[k]);
        }
    } else {
        for (k = 0; k < n; k++) {
            uint32_t z = feed_bits(v[k].z);
            if (feed_usable(z)) {
                FEED_RANGE(f->lo, f->hi, z);
            }
        }
    }
    if (fog >= 0) {
        for (k = 0; k < n; k++) {
            uint32_t z = feed_bits(v[k].z);
            if (feed_usable(z)) {
                FEED_RANGE(f->fog_lo[fog], f->fog_hi[fog], z);
            }
        }
    }
    r = &fr->strips[list][fr->nstrips[list]++];
    r->n = (uint16_t)n;
    r->state = (uint16_t)st;
    r->ifirst = r->icount = r->gfirst = r->gcount = 0;
    if (direct) {
        /* the corners as the GL takes them, and the kept triangles' indices */
        RD_GV* g = &fr->gv[fr->ngv];
        uint32_t base = (uint32_t)fr->ngv, *ix = &fr->dix[fr->ndix], *gx = &fr->dgix[fr->ndgix];
        uint32_t opaque = s->use_alpha ? 0 : 0xFF000000u;
        int glow = (kind & RD_K_GLOW) && off != 0;
        for (k = 0; k < n; k++, g++) {
            float w = 1.0f / v[k].z;
            g->x = v[k].x * w, g->y = v[k].y * w, g->z = 1.0f, g->w = w;
            g->u = v[k].u, g->v = v[k].v;
            g->rgba = feed_rgba(v[k].base | opaque);
            g->off = glow ? feed_rgba(0xFF000000u | (v[k].offset & 0xFFFFFFu)) : 0;
            g->s = w, g->t = 0.5f;
        }
        r->ifirst = fr->ndix, r->gfirst = fr->ndgix;
        for (k = 2; k < n; k++) {
            int ia = k & 1 ? k - 1 : k - 2, ib = k & 1 ? k - 2 : k - 1;
            if (!keep_of[k]) {
                continue;
            }
            ix[0] = base + (uint32_t)ia, ix[1] = base + (uint32_t)ib, ix[2] = base + (uint32_t)k;
            if (glow && ((v[ia].offset | v[ib].offset | v[k].offset) & 0xFFFFFFu) != 0) {
                gx[0] = ix[0], gx[1] = ix[1], gx[2] = ix[2];
                gx += 3;
            }
            ix += 3;
        }
        r->icount = (int)(ix - &fr->dix[fr->ndix]);
        r->gcount = (int)(gx - &fr->dgix[fr->ndgix]);
        r->first = fr->ngv;
        r->flags = (uint16_t)(flags | RD_S_GV);
        fr->ngv += n, fr->ndix += r->icount, fr->ndgix += r->gcount;
        return 1;
    }
    memcpy(&fr->corners[fr->ncorners], v, (size_t)n * sizeof *v);
    r->first = fr->ncorners;
    r->flags = (uint16_t)flags;
    fr->ncorners += n;
    return 1;
}

static int add_tri(int list, int state, const RD_VTX* a, const RD_VTX* b, const RD_VTX* c, int share, int stays, int culled) {
    RD_TRI* t;
    int i = rd_frame->ntris[list];
    if (i >= rd_frame->room[list]) {
#ifdef RD_SHARED_POOL
        if (!grow_part(rd_frame, list)) {
            rd_frame->dropped++;
            return 0;
        }
#else
        return 0;
#endif
    }
#ifdef __PSP__
    rd_tri_z(list, a, b, c);
#endif
    t = &rd_frame->tris[list][rd_frame->ntris[list]++];
    host_lines_new(t, sizeof *t, rd_frame->tris[list] + rd_frame->room[list]);
    HOST_WRITTEN(HOST_W_TRIS, sizeof *t);
    t->state = (uint16_t)state;
    t->share = (uint8_t)share;
    t->stays = (uint8_t)stays;
    t->v[0] = *a;
    t->v[1] = *b;
    t->v[2] = *c;
    if (rd_uvwide_on && !(uv_in(a->u, a->v) & uv_in(b->u, b->v) & uv_in(c->u, c->v))) {
        rd_frame->uvwide[state] = 1;     /* (as strip_store's) */
    }
    if (rd_frame->feed.on) {
        feed_tri(list, state, t, rd_frame->ntris[list] - 1);
    }
#ifdef __3DS__
    if (rd_seen && !rd_frame->seen[state] && (list != RD_TRANS || !rd_unseen(a, b, c))) {
        rd_frame->seen[state] = 1;
    }
#endif
    (void)culled;   /* the 3DS finds it again with the triangle's info, as its lists are built */
    return 1;
}

int rd_discard, rd_cull_early;
#ifdef __3DS__
int rd_seen, rd_group_info;
#endif

/* the back ends' area, from the same corners in the same order: in floats where doubles are library calls (the
   PSP's FPU has none) */
#ifdef __PSP__
typedef float RD_AREA;
#else
typedef double RD_AREA;
#endif

static RD_AREA area(const RD_VTX* a, const RD_VTX* b, const RD_VTX* c) {
    return ((RD_AREA)b->x - a->x) * ((RD_AREA)c->y - a->y) - ((RD_AREA)b->y - a->y) * ((RD_AREA)c->x - a->x);
}

static int tiny(RD_AREA d) {
    return (d < 0 ? -d : d) < (RD_AREA)RD_CULL_VAL;
}

#ifdef __PSP__
int rd_items;

/* run item's last triangle added: its count of them kept, or it made a plain triangle */
static void run_end(int list, int item, int ntri) {
    RD_TRI* t = &rd_frame->tris[list][item];
    if (ntri == 1) {
        t->stays = 1;
    } else {
        t[1].state = (uint16_t)ntri;
    }
}

/* rd_strip with rd_items: its runs of triangles that stay, from one whose share isn't (0, 2), as RD_STRIP items */
static void strip_items(const RD_STATE* s, int st, const RD_VTX* v, int n) {
    int list = s->list, i, added = 0, item = -1, ntri = 0;
    for (i = 2; i < n; i++) {
        const RD_VTX *a = i & 1 ? &v[i - 1] : &v[i - 2], *b = i & 1 ? &v[i - 2] : &v[i - 1];
        int stays = 1, share;
        if (s->cull != 0) {
            RD_AREA d = area(a, b, &v[i]);
            if (s->cull >= 2 && (s->cull == 2 ? d < 0 : d > 0)) {
                if (item >= 0) {
                    run_end(list, item, ntri);
                    item = -1;
                }
                added = 0;
                continue;
            }
            stays = !tiny(d);
        }
        if (item >= 0 && stays) {
            RD_TRI* tris = rd_frame->tris[list];      /* read again: a full part's add_tri may move it */
            int k = ntri - 1;
            if (k % 3 != 0 || rd_frame->ntris[list] < rd_frame->room[list]) {
                if (k % 3 == 0) {
                    RD_TRI* x = &tris[rd_frame->ntris[list]++];
                    host_lines_new(x, sizeof *x, tris + rd_frame->room[list]);
                    HOST_WRITTEN(HOST_W_TRIS, sizeof *x);
                }
                rd_tri_z(list, a, b, &v[i]);
                tris[item + 1 + k / 3].v[k % 3] = v[i];
                ntri++;
                continue;
            }
        }
        if (item >= 0) {
            run_end(list, item, ntri);
            item = -1;
        }
        share = !added ? 0 : i & 1 ? RD_SHARE(2, 1) : RD_SHARE(0, 2);
        if (stays && share != RD_SHARE(0, 2)) {
            int at = rd_frame->ntris[list];
            added = add_tri(list, st, a, b, &v[i], share, 1 | RD_STRIP | (i & 1 ? RD_ODD : 0), 0);
            if (added) {
                item = at;
                ntri = 1;
            }
        } else {
            added = add_tri(list, st, a, b, &v[i], share, stays, 0);
        }
    }
    if (item >= 0) {
        run_end(list, item, ntri);
    }
}
#endif

void rd_strip(const RD_STATE* s, const RD_VTX* v, int n) {
    int st, i, added = 0;
    if (rd_discard || (st = add_state(s)) < 0) {
        return;
    }
#ifdef __PSP__
    if (rd_items) {
        strip_items(s, st, v, n);
        return;
    }
#endif
    if (rd_frame->by_strips && n >= 3 && n <= 65535) {
        if (strip_store(s, st, v, n)) {
            return;
        }
        rd_frame->dropped_strips++;         /* no room: this one is not drawn */
        return;
    }
    for (i = 2; i < n; i++) {
        /* one winding for the whole strip */
        const RD_VTX *a = i & 1 ? &v[i - 1] : &v[i - 2], *b = i & 1 ? &v[i - 2] : &v[i - 1];
        int stays = 1;
        if (s->cull != 0) {
            RD_AREA d = area(a, b, &v[i]);
            /* every back end culls it by its winding (cull 2: area below 0, 3: above) */
            if (s->cull >= 2 && (s->cull == 2 ? d < 0 : d > 0)) {
                added = 0;
                continue;
            }
            stays = !tiny(d);
        }
        added = add_tri(s->list, st, a, b, &v[i], !added ? 0 : i & 1 ? RD_SHARE(2, 1) : RD_SHARE(0, 2), stays,
                        s->cull != 0 && !stays);
    }
}

#ifdef __3DS__
/* a quad's triangle culled by its state, by its area as the back ends find it */
static int quad_culled(const RD_STATE* s, const RD_VTX* a, const RD_VTX* b, const RD_VTX* c) {
    RD_AREA d;
    if (s->cull == 0) {
        return 0;
    }
    d = area(a, b, c);
    return tiny(d) || (s->cull == 2 && d < 0) || (s->cull == 3 && d > 0);
}
#else
#define quad_culled(s, a, b, c) 0
#endif

int rd_snap_x;

void rd_quad(const RD_STATE* s, const RD_VTX* v) {
    RD_VTX q[4];
    int st, first;
    if (rd_discard || (st = add_state(s)) < 0) {
        return;
    }
    if (rd_snap_x && v[0].x == v[3].x && v[1].x == v[2].x) {
        /* each side to the first column whose centre is at or past it */
        memcpy(q, v, sizeof q);
        q[0].x = q[3].x = ceilf(v[0].x - 0.5f);
        q[1].x = q[2].x = ceilf(v[1].x - 0.5f);
        v = q;
    }
#ifdef __PSP__
    if (rd_items) {
        RD_VTX d;
        rd_quad_last(&v[0], &v[1], &v[2], &d);
        if (memcmp(&d, &v[3], sizeof d) == 0) {
            if (add_tri(s->list, st, &v[0], &v[1], &v[2], 0, RD_QUAD | (s->cull == 0), 0)) {
                rd_tri_z(s->list, &v[0], &v[2], &v[3]);     /* its second triangle's */
            }
            return;
        }
    }
#endif
    if (rd_frame->by_strips) {
        /* its two triangles, (0, 1, 2) and (0, 2, 3), as the strip 1, 2, 0, 3 makes them, the same way round */
        RD_VTX q4[4];
        q4[0] = v[1], q4[1] = v[2], q4[2] = v[0], q4[3] = v[3];
        if (!strip_store(s, st, q4, 4)) {
            rd_frame->dropped_strips++;
        }
        return;
    }
    first = add_tri(s->list, st, &v[0], &v[1], &v[2], 0, s->cull == 0, quad_culled(s, &v[0], &v[1], &v[2]));
    add_tri(s->list, st, &v[0], &v[2], &v[3], first ? RD_SHARE(0, 2) : 0, s->cull == 0, quad_culled(s, &v[0], &v[2], &v[3]));
}

int rd_gpu_tl;
int rd_gpu_tl_kinds = 7, rd_gpu_tl_max = RD_GPU_GROUPS, rd_gpu_tl_trans;
float rd_gpu_tl_trans_deep;
uint32_t rd_gpu_tl_deep_left;
int rd_gpu_tl_two_pass;
uint32_t rd_gpu_tl_two_passed;
int rd_gpu_tl_alpha_pass;
uint32_t rd_gpu_tl_alpha_passed;
int rd_gpu_tl_nearclip;
uint32_t rd_gpu_tl_near_left;

__attribute__((section(".text.nlhot"))) int rd_gpu_put(const float m[16], float near_w) {
    RD_GPU_PUT* p;
    if (!rd_gpu_tl || rd_discard || rd_frame->nputs == RD_GPU_PUTS) {
        return -1;
    }
    p = &rd_frame->puts[rd_frame->nputs];
    memcpy(p->m, m, sizeof p->m);
    p->near_w = near_w;
    return rd_frame->nputs++;
}

/* in words: gcc calls memcpy for a struct over 64 bytes */
static void copy_words(void* to, const void* from, size_t n) {
    uint32_t w;
    size_t i;
    for (i = 0; i < n / 4; i++) {
        memcpy(&w, (const char*)from + 4 * i, 4);
        memcpy((char*)to + 4 * i, &w, 4);
    }
}

_Static_assert(sizeof(RD_GPU_GROUP) % 4 == 0, "copied in words");

/* drawn where its list's triangles sent so far end */
__attribute__((section(".text.nlhot"))) int rd_gpu_group(int put, const RD_STATE* s, const RD_GPU_GROUP* g) {
    RD_GPU_DRAW* d;
    int st, n, k, deep = s->list == RD_TRANS && rd_gpu_tl_trans_deep > 0.0f && !(g->wlo > 0.0f && g->whi <= g->wlo * rd_gpu_tl_trans_deep);
    /* a deep translucent group is sorted whole, at one depth: the triangles it passes through would go wrong,
       but for a two-sided shell, whose back faces are behind its front ones, and for one drawn its opaque texels
       first, which then hide what they cover whatever the order */
    int faces = deep && rd_gpu_tl_two_pass && g->two_sided;
    int alpha = s->list == RD_TRANS && (deep ? rd_gpu_tl_alpha_pass > 0 : rd_gpu_tl_alpha_pass > 1) &&
                s->src == RD_SRC_ALPHA && s->dst == RD_INV_SRC_ALPHA;
    int opaque = alpha && !s->use_alpha && !s->tex_alpha;     /* all its texels: no second pass */
    if (deep && !faces && !alpha) {
        rd_gpu_tl_deep_left++;
        return 0;
    }
    if (rd_gpu_tl_nearclip && put >= 0 && put < rd_frame->nputs && !(g->wlo >= rd_frame->puts[put].near_w)) {
        rd_gpu_tl_near_left++;
        return 0;
    }
    /* its draws: the opaque texels' pass, then all faces or the back's then the front's */
    n = alpha + (opaque ? 0 : faces ? 2 : 1);
    if (put < 0 || put >= rd_frame->nputs || rd_frame->ngroups + n > rd_gpu_tl_max || !(rd_gpu_tl_kinds >> g->kind & 1) ||
        (rd_gpu_take != NULL && !rd_gpu_take(s, g, rd_frame->puts[put].m)) || (st = add_state(s)) < 0) {
        return 0;
    }
    d = &rd_frame->groups[rd_frame->ngroups];
    copy_words(&d->g, g, sizeof *g);
    d->g.faces = 0;
    d->g.alpha_pass = 0;
    d->put = (uint16_t)put;
    d->state = (uint16_t)st;
#ifdef __3DS__
    rd_frame->seen[st] = 1;
#endif
    d->at = rd_frame->ntris[s->list];
    for (k = 1; k < n; k++) {
        d[k] = d[0];
    }
    k = 0;
    if (alpha) {
        d[0].g.alpha_pass = 1;
        d[0].g.key = faces ? g->key_far : g->key;
        rd_gpu_tl_alpha_passed++;
        k = 1;
    }
    if (faces && !opaque) {
        d[k].g.faces = 1;
        d[k].g.key = g->key_far;
        d[k + 1].g.faces = 2;
        d[k + 1].g.key = g->key_near;
        rd_gpu_tl_two_passed++;
    }
    for (; k < n; k++) {
        d[k].g.alpha_pass = (uint8_t)(alpha ? 2 : 0);
    }
    rd_frame->ngroups += n;
#ifdef __3DS__
    if (rd_group_info) {
        for (k = 0; k < n; k++) {
            RD_GPU_INFO q;
            q.wlo = g->wlo;
            q.whi = g->whi;
            q.key = d[k].g.key;
            q.near_w = rd_frame->puts[put].near_w;
            q.at = rd_frame->ntris[s->list];
            q.mesh = (int16_t)(g->mesh >= 0 && g->mesh <= 32767 ? g->mesh : -1);
            q.list = s->list;
            q.free = (uint8_t)rd_order_free(s);
            rd_frame->ginfo[d - rd_frame->groups + k] = q;
        }
    }
#endif
    return 1;
}

int (*rd_gpu_take)(const RD_STATE* s, const RD_GPU_GROUP* g, const float m[16]);
int (*rd_gpu_part)(int draw, const RD_STATE* s, RD_GPU_GROUP* g, const float m[16], float near_w, uint32_t* cpu);

int rd_gpu_group_part(int put, const RD_STATE* s, const RD_GPU_GROUP* g, uint32_t* cpu) {
    RD_GPU_DRAW* d;
    RD_GPU_GROUP part;
    int st, k;
    if (rd_gpu_part == NULL || s->list == RD_TRANS || put < 0 || put >= rd_frame->nputs ||
        rd_frame->ngroups + 1 > rd_gpu_tl_max || !(rd_gpu_tl_kinds >> g->kind & 1)) {
        return 0;
    }
    copy_words(&part, g, sizeof part);
    part.faces = 0;
    part.alpha_pass = 0;
    /* the state first: a part taken is the frame's next group */
    if ((st = add_state(s)) < 0 ||
        (k = rd_gpu_part(rd_frame->ngroups, s, &part, rd_frame->puts[put].m, rd_frame->puts[put].near_w, cpu)) == 0) {
        return 0;
    }
    if (k == 2) {
        return 1;
    }
    d = &rd_frame->groups[rd_frame->ngroups++];
    copy_words(&d->g, &part, sizeof part);
    d->put = (uint16_t)put;
    d->state = (uint16_t)st;
    d->at = rd_frame->ntris[s->list];
    return 1;
}

#if !defined(__3DS__) && !defined(__PSP__)
/* only the 3DS's and the PSP's back ends draw them */
int rd_gpu_mesh_make(const NL_MESH* m) {
    (void)m;
    return -1;
}

void rd_gpu_mesh_free(int id) {
    (void)id;
}

uint32_t rd_gpu_mesh_room(void) {
    return 0;
}
#endif

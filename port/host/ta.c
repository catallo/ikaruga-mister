/* ta.c: the PowerVR2's tile accelerator, as the SH-4 side sees it: the parameter stream written to the store queues
   (global parameters with PCW/ISP/TSP/TCW words, vertex parameters, end-of-strip and end-of-list), decoded into
   rd_strip/rd_quad calls with an RD_STATE made from ISP/TSP/TCW; and the texture memory those words point into.
   Written from the format. Not done: modifier volumes (skipped), YUV and bump textures (drawn untextured), two-volume
   second parts, the user tile clip, mip levels (the top level is sampled). */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../render/rd.h"
#include "ta.h"
#include "port_sq_host.h"

uint8_t ika_vram[IKA_VRAM_SIZE];
unsigned ika_ta_stat_chunks, ika_ta_stat_strips, ika_ta_stat_sprites, ika_ta_stat_frame_strips,
    ika_ta_stat_last_render_strips;
static unsigned vram_gen = 1;

/* ---- texture memory ---- */
static uint32_t vram_off(uint32_t a)
{
    return a & (IKA_VRAM_SIZE - 1);     /* 0xA4xxxxxx, 0x05xxxxxx, 0x04xxxxxx and bare offsets all fold */
}
void ika_vram_write(uint32_t addr, const void *src, uint32_t n)
{
    uint32_t o = vram_off(addr);
    if (o + n > IKA_VRAM_SIZE) n = IKA_VRAM_SIZE - o;
    memcpy(ika_vram + o, src, n);
    vram_gen++;
}
void *ika_vram_ptr(uint32_t addr) { vram_gen++; return ika_vram + vram_off(addr); }

void ika_pal_write(unsigned i, uint32_t raw, int mode)
{
    uint32_t a, r, g, b, c5[32];
    int k;
    for (k = 0; k < 32; k++) c5[k] = (uint32_t)(k << 3 | k >> 2);
    switch (mode & 3) {
    case 0: a = raw & 0x8000 ? 255 : 0; r = c5[raw >> 10 & 31]; g = c5[raw >> 5 & 31]; b = c5[raw & 31]; break;
    case 1: a = 255; r = c5[raw >> 11 & 31]; g = (raw >> 5 & 63) << 2 | (raw >> 9 & 3); b = c5[raw & 31]; break;
    case 2: a = (raw >> 12 & 15) * 17; r = (raw >> 8 & 15) * 17; g = (raw >> 4 & 15) * 17; b = (raw & 15) * 17; break;
    default: rd_palette[i & 1023] = raw; rd_palette_serial++; return;
    }
    rd_palette[i & 1023] = a << 24 | r << 16 | g << 8 | b;
    rd_palette_serial++;
}

/* ---- textures: PVR formats to rd's (16-bit texels, or a byte a texel for the palettes, untwiddled) ---- */
enum { PF_1555, PF_565, PF_4444, PF_YUV, PF_BUMP, PF_PAL4, PF_PAL8 };

static uint32_t spread(uint32_t v)
{
    uint32_t i = 0, k;
    for (k = 0; v >> k; k++) i |= (v >> k & 1) << (2 * k);
    return i;
}
/* texel (x, y) of a twiddled w x h texture is at col[x] + row[y] */
static uint32_t tw_col[1024], tw_row[1024];
static void tw_axes(uint32_t w, uint32_t h)
{
    uint32_t n = w < h ? w : h, x, y;
    for (x = 0; x < w; x++) tw_col[x] = (w > h ? x / n * n * n : 0) + (spread(x % n) << 1);
    for (y = 0; y < h; y++) tw_row[y] = (w > h ? 0 : y / n * n * n) + spread(y % n);
}
/* a mip-mapped texture's smaller levels come first, the top level after them: the 1x1 level is at texel 3 (byte 6 of a
   16-bit texture: the 8x8 top level is at byte 0x30, the 64x64 at 0xAB0), so the sizes' sum and 3 texels of padding */
static uint32_t mip_offset(uint32_t n)
{
    uint32_t t = 3, s;
    for (s = 1; s < n; s <<= 1) t += s * s;
    return t;
}

typedef struct {
    uint32_t key[3];
    unsigned gen;
    RD_TEXTURE t;
    uint32_t sum;
    uint32_t addr;      /* the texture memory offset it was decoded from */
    unsigned epoch;     /* ctex_epoch when it was last given out: rd draws its states' texels at the frame's end */
    int inuse;
} CTEX;
#define NCTEX 1024
static CTEX ctex[NCTEX];
static unsigned ctex_epoch = 1;     /* moved on by ika_ta_frame at each render */

/* the entries in use by their key's hash, chained (index + 1; 0 ends a chain): get_texture's search. It was a table of
   the 1,024 last found by hash, and on a miss a walk of all 1,024 entries: 9% of the drawing's time in stage 4's late
   frames on the DE10 (2026-12-02). An entry joins at its making and leaves when ctex_slot takes its slot; a key is in
   at most one entry, so the one found is the one the walk found */
#define NCHASH 2048
static uint16_t chash_head[NCHASH], chash_next[NCTEX];
static unsigned chash_of(uint32_t k0, uint32_t k1) { return ((k0 ^ k1 * 0x9E3779B1u) * 0x85EBCA6Bu) >> 21; }
static void chash_add(CTEX *c)
{
    unsigned h = chash_of(c->key[0], c->key[1]);
    chash_next[c - ctex] = chash_head[h];
    chash_head[h] = (uint16_t)(c - ctex + 1);
}
static void chash_remove(CTEX *c)
{
    uint16_t *p = &chash_head[chash_of(c->key[0], c->key[1])], me = (uint16_t)(c - ctex + 1);
    while (*p && *p != me) p = &chash_next[*p - 1];
    if (*p) *p = chash_next[me - 1];
}

extern int ika_tex_live(uint32_t off, uint32_t n);
static void free_later(void *p);     /* texels freed once the frame drawing them is done */      /* kamui.c: the n bytes at off are in an allocated texture block */

/* a slot for a new entry: a free one; else one whose texture is gone (its address is no longer allocated), else the one
   given out longest ago. Entries given out in the frame being drawn are kept (their texels are still to be drawn).
   NULL when there is none. The old texels are freed. */
static CTEX *ctex_slot(void)
{
    int i, pick = -1;
    for (i = 0; i < NCTEX; i++)
        if (!ctex[i].inuse) return &ctex[i];
    for (i = 0; i < NCTEX; i++) {
        CTEX *c = &ctex[i];
        if (c->epoch + 1 >= ctex_epoch) continue;    /* given out this frame or the last (still being drawn) */
        if (!ika_tex_live(c->addr, 1)) { pick = i; break; }
        if (pick < 0 || c->epoch < ctex[pick].epoch) pick = i;
    }
    if (pick < 0) return NULL;
    chash_remove(&ctex[pick]);
    free_later(ctex[pick].t.texels);
    memset(&ctex[pick], 0, sizeof ctex[pick]);
    return &ctex[pick];
}

/* texels given up while the frame before may still be drawing them (the MiSTer draws a frame on its own thread while
   the game makes the next): freed at the next render, when that frame is done (ika_ta_frame) */
static void **late_free;
static int nlate_free, max_late_free;
static void free_later(void *p)
{
    if (nlate_free == max_late_free) {
        int m = max_late_free ? max_late_free * 2 : 64;
        void **q = realloc(late_free, (size_t)m * sizeof *q);
        if (!q) { return; }          /* (kept: a few bytes lost rather than texels freed under the drawing) */
        late_free = q, max_late_free = m;
    }
    late_free[nlate_free++] = p;
}

static uint32_t checksum(const void *p, size_t n)
{
    const uint8_t *b = p;
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

/* the texture the TCW and TSP's size words name, decoded; NULL when it isn't a format drawn */
static const RD_TEXTURE *get_texture(uint32_t tcw, uint32_t tsp)
{
    int w = 8 << (tsp >> 3 & 7), h = 8 << (tsp & 7);
    int pf = tcw >> 27 & 7, mm = tcw >> 31 & 1, vq = tcw >> 30 & 1, nontw = tcw >> 26 & 1;
    uint32_t addr = (tcw & 0x1FFFFF) * 8, key[3];
    int x, y;
    CTEX *c = NULL;
    uint8_t *out;
    size_t npx = (size_t)w * h, esz;

    if (pf > PF_PAL8 || pf == PF_YUV || pf == PF_BUMP) return NULL;
    if (pf >= PF_PAL4) { vq = 0; nontw = 0; }
    key[0] = tcw & 0xFFFFFFFFu;
    key[1] = (uint32_t)(w | h << 16);
    key[2] = 0;
    {   /* the one asked for last, most often (a model's strips share a texture); else the key's chain (chash_head:
           stage 4's 1,200 polygon headers a frame take turns with 300 textures) */
        static CTEX *last;
        if (last && last->inuse && last->key[0] == key[0] && last->key[1] == key[1]) c = last;
        else {
            unsigned e = chash_head[chash_of(key[0], key[1])];
            for (; e; e = chash_next[e - 1])
                if (ctex[e - 1].key[0] == key[0] && ctex[e - 1].key[1] == key[1]) { c = &ctex[e - 1]; break; }
        }
        if (c) last = c;
    }
    if (c) c->epoch = ctex_epoch;
    if (c && c->gen == vram_gen) return &c->t;
    esz = pf >= PF_PAL4 ? 1 : 2;
    if (!c) {
        c = ctex_slot();
        if (!c) {
            if (getenv("IKA_TEXDBG")) { extern int ika_frame_count; fprintf(stderr, "texfull f%d tcw %08X %dx%d\n", ika_frame_count, tcw, w, h); }
            return NULL;
        }
        c->inuse = 1;
        c->epoch = ctex_epoch;
        c->key[0] = key[0]; c->key[1] = key[1];
        chash_add(c);
        c->addr = addr;
        c->t.texels = malloc(npx * 2);
        c->t.width = w; c->t.height = h; c->t.format = pf;
    }
    else {
        /* decoded again (the texture memory changed): into new texels, the old freed after the frame drawing them */
        void *fresh = malloc(npx * 2);
        if (fresh) { free_later(c->t.texels); c->t.texels = fresh; }
    }
    out = c->t.texels;
    {
        const uint8_t *b = ika_vram + vram_off(addr);
        const uint16_t *p = (const uint16_t *)b;
        size_t room = IKA_VRAM_SIZE - vram_off(addr);
        uint8_t *tmp = out;
        if (room < npx * esz / (vq ? 4 : 1)) { c->gen = vram_gen; return NULL; }
        if (vq) {
            const uint8_t *index = b + 2048;
            if (mm && w > 1) {
                uint32_t s;
                index += 1;
                for (s = 2; s < (uint32_t)w; s <<= 1) index += (s / 2) * (s / 2);
            }
            tw_axes((uint32_t)w / 2, (uint32_t)h / 2);
            for (y = 0; y < h; y += 2) {
                const uint8_t *row = index + tw_row[y / 2];
                uint16_t *o = (uint16_t *)tmp + (size_t)y * w;
                for (x = 0; x < w; x += 2) {
                    const uint16_t *cb = p + row[tw_col[x / 2]] * 4;
                    o[x] = cb[0]; o[x + 1] = cb[2]; o[x + w] = cb[1]; o[x + w + 1] = cb[3];
                }
            }
        } else if (nontw) {
            memcpy(tmp, p, npx * 2);      /* the stride register is not modelled: the row is the width */
        } else {
            tw_axes((uint32_t)w, (uint32_t)h);
            if (pf == PF_PAL4) {
                if (mm) b += mip_offset((uint32_t)w) / 2;
                for (y = 0; y < h; y++)
                    for (x = 0; x < w; x++) {
                        uint32_t k = tw_col[x] + tw_row[y];
                        tmp[y * w + x] = (uint8_t)(b[k >> 1] >> ((k & 1) * 4) & 15);
                    }
            } else if (pf == PF_PAL8) {
                if (mm) b += mip_offset((uint32_t)w);
                for (y = 0; y < h; y++)
                    for (x = 0; x < w; x++) tmp[y * w + x] = b[tw_col[x] + tw_row[y]];
            } else {
                if (mm) p += mip_offset((uint32_t)w);
                for (y = 0; y < h; y++)
                    for (x = 0; x < w; x++) ((uint16_t *)tmp)[y * w + x] = p[tw_col[x] + tw_row[y]];
            }
        }
    }
    c->gen = vram_gen;
    {
        uint32_t s = checksum(out, npx * esz);
        if (s != c->sum || !c->t.serial) { if (getenv("IKA_TEXDBG")) { extern int ika_frame_count; fprintf(stderr, "texchg f%d tcw %08X %dx%d serial %u\n", ika_frame_count, tcw, w, h, c->t.serial); } c->sum = s; c->t.serial++; }
    }
    return &c->t;
}

/* ---- the parameter stream ---- */
enum { P_END = 0, P_CLIP = 1, P_OBJ = 2, P_POLY = 4, P_SPRITE = 5, P_VERTEX = 7 };

static struct {
    RD_STATE st;
    uint32_t pcw, isp, tsp, tcw;
    int textured, uv16, col_type, offset, volume, sprite, modvol, list;
    float face[4], foff[4];     /* intensity modes' face and offset colours (A R G B, 0..1) */
    uint32_t sbase, soff;       /* a sprite's colours */
    int valid;
} g;

#define MAXV 1024
static RD_VTX sv[MAXV];
static int nsv;

static uint32_t buf[16];
static int have, want;     /* chunks */

static float f(uint32_t w) { float x; memcpy(&x, &w, 4); return x; }
static float bf16(uint32_t h) { return f(h << 16); }
#include "pack4.h"

/* IKA_TADUMP=n: each strip of frame n, its state and vertices, to stderr; or, for the frame a capture asked for (F9:
   video.c's ika_capture_request), to its file */
int ika_capture_frame = -1;
static uint32_t first_raw[16];   /* a strip's first vertex as the game sent it (the dump prints it) */
FILE *ika_capture_out;
static void dump_strip(void)
{
    static int want = -2;
    extern int ika_frame_count;
    FILE *o;
    int i;
    if (want == -2) want = getenv("IKA_TADUMP") ? atoi(getenv("IKA_TADUMP")) : -1;
    if (want == ika_frame_count) o = stderr;
    else if (ika_capture_frame == ika_frame_count && ika_capture_out) o = ika_capture_out;
    else return;
    fprintf(o, "ta: strip of %d: list %d depth %d zw %d blend %d/%d shade %d alpha %d/%d tex %p pal %u cull %d\n",
            nsv, g.st.list, g.st.depth, g.st.zwrite, g.st.src, g.st.dst, g.st.shading, g.st.use_alpha, g.st.tex_alpha,
            (const void *)g.st.tex, g.st.palette, g.st.cull);
    fprintf(o, "ta:   pcw %08X col_type %d textured %d offset %d volume %d; first vertex %08X %08X %08X %08X %08X %08X "
               "%08X %08X | %08X %08X %08X %08X %08X %08X %08X %08X\n", g.pcw, g.col_type, g.textured, g.offset,
            g.volume, first_raw[0], first_raw[1], first_raw[2], first_raw[3], first_raw[4], first_raw[5], first_raw[6],
            first_raw[7], first_raw[8], first_raw[9], first_raw[10], first_raw[11], first_raw[12], first_raw[13],
            first_raw[14], first_raw[15]);
    if (g.st.tex) {
        const RD_TEXTURE *t = g.st.tex;
        int bpp = (t->format == RD_PAL4 || t->format == RD_PAL8) ? 1 : 2, nz = 0, k, n = t->width * t->height;
        for (k = 0; k < n; k++) nz += bpp == 1 ? ((const uint8_t *)t->texels)[k] != 0 : ((const uint16_t *)t->texels)[k] != 0;
        fprintf(o, "ta:   tcw %08X tsp %08X face %g %g %g %g offset %g %g %g %g\n", g.tcw, g.tsp, g.face[0], g.face[1],
                g.face[2], g.face[3], g.foff[0], g.foff[1], g.foff[2], g.foff[3]);
        fprintf(o, "ta:   texture %dx%d format %d: %d of %d texels non-zero; palette[%u+1] %08X\n", t->width, t->height,
                t->format, nz, n, g.st.palette, (unsigned)rd_palette[(g.st.palette + 1) & 1023]);
    }
    for (i = 0; i < nsv; i++)
        fprintf(o, "ta:   (%.1f, %.1f, 1/w %g) uv (%g, %g) base %08X offset %08X\n", sv[i].x, sv[i].y, sv[i].z,
                sv[i].u, sv[i].v, sv[i].base, sv[i].offset);
}

/* IKA_STRIPSUM=1: every strip and quad given to the renderer summed as it goes (its state, its corners), the sum
   printed every 250 frames and at the run's end: two builds that draw the same give the same lines
   (port/tools/own_game_check.sh compares the decompiled library's build with the port's own). A colour the state does
   not use is left out (the game leaves what it likes there). IKA_STRIPDUMP=n: frame n's, each printed. */
static int sum_on = -1, sum_dump = -1;
static uint32_t sum_run = 2166136261u;
static unsigned sum_count;
static void sum_add(const void *p, size_t n)
{
    const uint8_t *b = p;
    while (n--) sum_run = (sum_run ^ *b++) * 16777619u;
}

static void sum_strip(const RD_STATE *s, const RD_VTX *v, int n, int tested, int quad)
{
    extern int ika_frame_count;
    int i, tex = s->tex ? (int)((const CTEX *)((const char *)s->tex - offsetof(CTEX, t)) - ctex) : -1;
    uint8_t st[20];
    if (sum_on < 0) {
        sum_on = getenv("IKA_STRIPSUM") && atoi(getenv("IKA_STRIPSUM")) != 0;
        sum_dump = getenv("IKA_STRIPDUMP") ? atoi(getenv("IKA_STRIPDUMP")) : -1;
    }
    if (!sum_on && sum_dump != ika_frame_count) return;
    st[0] = s->list, st[1] = s->depth, st[2] = s->zwrite, st[3] = s->src, st[4] = s->dst, st[5] = s->shading;
    st[6] = s->use_alpha, st[7] = s->tex_alpha, st[8] = s->bilinear, st[9] = s->offset, st[10] = s->flat;
    st[11] = s->fog, st[12] = s->uv_mode, st[13] = s->mip_d, st[14] = s->cull, st[15] = s->origin;
    st[16] = (uint8_t)s->palette, st[17] = (uint8_t)(s->palette >> 8), st[18] = (uint8_t)tested, st[19] = (uint8_t)quad;
    sum_add(st, sizeof st);
    sum_add(&tex, sizeof tex);
    if (s->tex) {       /* and its texels, as they were decoded */
        const CTEX *c = (const CTEX *)((const char *)s->tex - offsetof(CTEX, t));
        sum_add(&c->sum, sizeof c->sum);
    }
    sum_add(&n, sizeof n);
    for (i = 0; i < n; i++) {
        sum_add(&v[i], 5 * sizeof(float) + sizeof(uint32_t));
        if (s->offset) {    /* (not its alpha, which nothing draws with: a cut multi-light corner's is left as it was) */
            uint32_t rgb = v[i].offset & 0x00FFFFFFu;
            sum_add(&rgb, sizeof rgb);
        }
    }
    sum_count++;
    if (sum_dump == ika_frame_count) {
        fprintf(stderr, "strip %s of %d: list %d depth %d zw %d blend %d/%d shade %d alpha %d/%d bil %d off %d flat %d fog %d uv %d "
                "mip %d cull %d tex %d pal %u tested %d\n", quad ? "(a quad)" : "", n, s->list, s->depth, s->zwrite, s->src,
                s->dst, s->shading, s->use_alpha, s->tex_alpha, s->bilinear, s->offset, s->flat, s->fog, s->uv_mode,
                s->mip_d, s->cull, tex, s->palette, tested);
        for (i = 0; i < n; i++)
            fprintf(stderr, "  %.9g %.9g %.9g uv %.9g %.9g base %08X offset %08X\n", v[i].x, v[i].y, v[i].z, v[i].u,
                    v[i].v, v[i].base, s->offset ? v[i].offset & 0x00FFFFFFu : 0);
    }
}

/* what is drawn besides strips, summed too: the background plane's corners and colours, the fog's table, colour and
   density (host/video.c and host/kamui.c call this with what they are given) */
void ika_ta_sum_other(const void *p, unsigned n)
{
    if (sum_on < 0) {
        sum_on = getenv("IKA_STRIPSUM") && atoi(getenv("IKA_STRIPSUM")) != 0;
        sum_dump = getenv("IKA_STRIPDUMP") ? atoi(getenv("IKA_STRIPDUMP")) : -1;
    }
    if (sum_on) sum_add(p, n);
}

void ika_ta_sum_print(int frame)
{
    if (sum_on > 0) sum_add(rd_palette, sizeof rd_palette);     /* the palettes, as they are now */
    if (sum_on > 0) fprintf(stderr, "ika: strips to frame %d: %08x (%u)\n", frame, (unsigned)sum_run, sum_count);
}

/* the strip being made is of triangles its maker tested (the port's Easy strip writers: facing, size, on the screen):
   rd is told, and its back end draws them all (rd_list.h's RD_S_TESTED). Off at every polygon header */
/* ika_hud_wide (the MiSTer's front end sets it for a picture of 240 lines; IKA_HUD_WIDE=0 not): the chain's box, the
   smallest lettering the game has ("CHAIN STATUS", five pixels a letter), is drawn twice as long, so each column of
   its texels has a line of the screen again: the game stands on its side there, and half the lines are half the
   letters' width, which no filter makes readable. Everything the game draws flat in the box's place (the box, its
   end, the chain's marks in it) is stretched about the box's outer end: player 1's from its start, player 2's from
   its end. Not the arcade's layout: only there, and only what goes to the renderer (the sums are of the game's own) */
int ika_hud_wide;
#define HUD_X0 566.0f
#define HUD_X1 602.0f
static const RD_VTX *hud_wide(const RD_VTX *v, int n, RD_VTX *out)
{
    static int forced = -1;             /* IKA_HUD_WIDE=1: in any picture (to look at it on the PC) */
    int i, side;
    if (forced < 0) forced = getenv("IKA_HUD_WIDE") != NULL && atoi(getenv("IKA_HUD_WIDE")) == 1;
    if ((!ika_hud_wide && !forced) || n > 8) return v;
    side = v[0].y < 240.0f ? 0 : 1;
    for (i = 0; i < n; i++) {
        float lo = side ? 386.0f : 18.0f, hi = side ? 462.0f : 94.0f;
        if (v[i].z < 1.0005f || v[i].x < HUD_X0 || v[i].x > HUD_X1 || v[i].y < lo || v[i].y > hi) return v;
    }
    for (i = 0; i < n; i++) {
        out[i] = v[i];
        out[i].y = side ? 460.0f - 2.0f * (460.0f - v[i].y) : 20.0f + 2.0f * (v[i].y - 20.0f);
    }
    return out;
}

static int strip_tested;
void ika_ta_strip_tested(int on) { strip_tested = on; }

static void flush_strip(void)
{
    if (nsv >= 3) {
        extern int rd_strip_tested;
        dump_strip();
        sum_strip(&g.st, sv, nsv, strip_tested, 0);
        rd_strip_tested = strip_tested;
        {
            RD_VTX wide[8];
            rd_strip(&g.st, hud_wide(sv, nsv, wide), nsv);
        }
        rd_strip_tested = 0;
        ika_ta_stat_strips++;
        ika_ta_stat_frame_strips++;
    }
    nsv = 0;
}

/* the state the global parameter's words make */
static void make_state(void)
{
    RD_STATE *s = &g.st;
    uint32_t isp = g.isp, tsp = g.tsp;
    memset(s, 0, sizeof *s);
    s->list = g.list == 4 ? RD_PUNCH : g.list == 2 ? RD_TRANS : RD_OPAQUE;
    s->depth = (uint8_t)(isp >> 29);
    s->cull = (uint8_t)(isp >> 27 & 3);
    s->zwrite = !(isp >> 26 & 1);
    s->shading = (uint8_t)(tsp >> 6 & 3);
    s->bilinear = (tsp >> 13 & 3) != 0;
    s->offset = (uint8_t)g.offset;
    s->flat = !(g.pcw >> 1 & 1);
    s->fog = (uint8_t)(tsp >> 22 & 3);
    s->uv_mode = (uint8_t)(tsp >> 15 & 15);
    s->mip_d = (uint8_t)(tsp >> 8 & 15);
    s->origin = RD_SCENE;
    if (s->list == RD_OPAQUE || s->list == RD_PUNCH) {
        /* the opaque lists ignore the blend: source as it is, alpha 1 */
        s->src = RD_ONE; s->dst = RD_ZERO;
        s->use_alpha = 0;
        s->tex_alpha = s->list == RD_PUNCH;
    } else {
        s->src = (uint8_t)(tsp >> 29); s->dst = (uint8_t)(tsp >> 26 & 7);
        s->use_alpha = (uint8_t)(tsp >> 20 & 1);
        s->tex_alpha = !(tsp >> 19 & 1);
    }
    if (g.textured) {
        s->tex = get_texture(g.tcw, tsp);
        if (s->tex) {
            int pf = s->tex->format;
            s->palette = (uint16_t)(pf >= PF_PAL4 ? (g.tcw >> 21 & 63) * 16 : 0);
        }
    }
}

/* the run's counts for the frame-time log (video.c prints what a frame added): blocks fed through the queue, polygon
   headers, sprites, vertices through the queue, corners handed straight in */
unsigned ika_ta_stat_feeds, ika_ta_stat_headers, ika_ta_stat_qverts;
static int hdr_kept;                    /* g.st is the state of the header remembered (process_global) */
static void process_global(const uint32_t *w, int type)
{
    ika_ta_stat_headers++;
    flush_strip();
    strip_tested = 0;
    g.pcw = w[0];
    g.list = w[0] >> 24 & 7;
    if (type == P_SPRITE) {
        g.sprite = 1; g.modvol = 0;
        g.textured = w[0] >> 3 & 1; g.offset = w[0] >> 2 & 1; g.uv16 = 1; g.col_type = 0; g.volume = 0;
        g.isp = w[1]; g.tsp = w[2]; g.tcw = w[3];
        g.sbase = w[4]; g.soff = w[5];
        ika_ta_stat_sprites++;
    } else if (g.list == 1 || g.list == 3) {
        g.sprite = 0; g.modvol = 1;      /* a modifier volume's: its triangles are not drawn */
        g.isp = w[1];
        return;
    } else {
        g.sprite = 0; g.modvol = 0;
        /* the offset bit counts only with a texture (the PVR ignores it on untextured polygons: their intensity
           header stays 32 bytes, the face colour in words 4-7) */
        g.textured = w[0] >> 3 & 1; g.offset = g.textured && (w[0] >> 2 & 1); g.uv16 = w[0] & 1;
        g.col_type = w[0] >> 4 & 3; g.volume = w[0] >> 6 & 1;
        g.isp = w[1]; g.tsp = w[2]; g.tcw = w[3];
        if (g.col_type == 2) {
            int k;
            /* polygon type 1 (32 bytes): the face colour in words 4-7. Type 2, with an offset colour (64 bytes): words
               4-7 are not used (Ninja leaves them as they were: njStartVertexIntensityOpaqueSpec), the face colour is
               words 8-11 and the offset colour words 12-15. Taking 4-7 there drew a frame's models with the store
               queue's leftovers as their colour (stage 1's tower went black for a frame) */
            if (g.offset) {
                for (k = 0; k < 4; k++) g.face[k] = f(w[8 + k]);
                for (k = 0; k < 4; k++) g.foff[k] = f(w[12 + k]);
            } else {
                for (k = 0; k < 4; k++) g.face[k] = f(w[4 + k]);
                memset(g.foff, 0, sizeof g.foff);
            }
        }
    }
    g.valid = 1;
    {   /* the state is the last header's when its words that make it are (a sprite's or a model's pieces one after
           another: stage 4 sends 1,200 headers a frame); not across a frame (a texture is marked as used by being
           looked up) or a change of the texture memory */
        static uint32_t was[5], was_gen, was_frame;
        static int keep = -1;           /* (IKA_TA_KEEP=0: made anew every time, for a comparison) */
        uint32_t now[5] = { w[0], g.isp, g.tsp, g.tcw, (uint32_t)type };
        if (keep < 0) keep = !(getenv("IKA_TA_KEEP") && atoi(getenv("IKA_TA_KEEP")) == 0);
        if (keep && hdr_kept && was_gen == vram_gen && was_frame == ctex_epoch && memcmp(was, now, sizeof now) == 0) return;
        memcpy(was, now, sizeof now);
        was_gen = vram_gen, was_frame = ctex_epoch, hdr_kept = 1;
    }
    make_state();
}

/* the run's vertex parameters through the queue by their kind, for lib.c's last line: sprites, modifier volumes or
   none valid, then col_type (0 packed, 1 floats, 2 and 3 intensity) with and without a texture */
unsigned ika_ta_stat_kinds[10];
static void process_vertex(const uint32_t *w)
{
    RD_VTX v;
    ika_ta_stat_kinds[g.sprite ? 0 : g.modvol || !g.valid ? 1 : 2 + (g.col_type & 3) * 2 + (g.textured != 0)]++;
    ika_ta_stat_qverts++;
    if (g.modvol || !g.valid) { nsv = 0; return; }
    if (nsv == 0) memcpy(first_raw, w, sizeof first_raw);
    if (g.sprite) {
        RD_VTX q[4];
        int i;
        float uv[3][2];
        memset(q, 0, sizeof q);
        q[0].x = f(w[1]); q[0].y = f(w[2]); q[0].z = f(w[3]);
        q[1].x = f(w[4]); q[1].y = f(w[5]); q[1].z = f(w[6]);
        q[2].x = f(w[7]); q[2].y = f(w[8]); q[2].z = f(w[9]);
        q[3].x = f(w[10]); q[3].y = f(w[11]); q[3].z = q[0].z + q[2].z - q[1].z;
        if (g.textured) {
            for (i = 0; i < 3; i++) { uv[i][0] = bf16(w[13 + i] >> 16); uv[i][1] = bf16(w[13 + i] & 0xFFFF); }
            for (i = 0; i < 3; i++) { q[i].u = uv[i][0]; q[i].v = uv[i][1]; }
            q[3].u = uv[0][0] + uv[2][0] - uv[1][0];
            q[3].v = uv[0][1] + uv[2][1] - uv[1][1];
        }
        for (i = 0; i < 4; i++) { q[i].base = g.sbase; q[i].offset = g.soff; }
        sum_strip(&g.st, q, 4, 0, 1);
        {
            RD_VTX wide[8];
            rd_quad(&g.st, hud_wide(q, 4, wide));
        }
        ika_ta_stat_strips++;
        ika_ta_stat_frame_strips++;
        return;
    }
    memset(&v, 0, sizeof v);
    v.x = f(w[1]); v.y = f(w[2]); v.z = f(w[3]);
    v.base = 0xFFFFFFFFu;
    if (g.textured) {
        if (g.uv16) { v.u = bf16(w[4] >> 16); v.v = bf16(w[4] & 0xFFFF); }
        else { v.u = f(w[4]); v.v = f(w[5]); }
        switch (g.col_type) {
        case 0: v.base = w[6]; v.offset = w[7]; break;
        case 1: v.base = pack4(f(w[8]), f(w[9]), f(w[10]), f(w[11])); v.offset = pack4(f(w[12]), f(w[13]), f(w[14]), f(w[15])); break;
        default: {
            float i0 = f(w[6]), i1 = f(w[7]);
            v.base = pack4(g.face[0], g.face[1] * i0, g.face[2] * i0, g.face[3] * i0);
            v.offset = pack4(g.foff[0], g.foff[1] * i1, g.foff[2] * i1, g.foff[3] * i1);
        }
        }
    } else {
        switch (g.col_type) {
        case 0: v.base = g.volume ? w[4] : w[6]; break;
        case 1: v.base = pack4(f(w[4]), f(w[5]), f(w[6]), f(w[7])); break;
        default: {
            float i0 = f(g.volume ? w[4] : w[6]);
            v.base = pack4(g.face[0], g.face[1] * i0, g.face[2] * i0, g.face[3] * i0);
        }
        }
    }
    if (nsv < MAXV) sv[nsv++] = v;
    if (w[0] >> 28 & 1) flush_strip();     /* end of strip */
}

/* The port's Easy strip writer's corners (match/src/nj_cnk_strip.c's easy_strips_facing), straight in: what
   process_vertex makes of the writer's 32-byte vertex parameter (words 1-3 x, y, 1/w; with a texture 4-5 u, v and 6-7
   the entry's fourth word and, as a float, that less 1; without one 6 the fourth word: an intensity polygon's
   intensities, a packed-colour one's base and offset), without the parameter
   written to the list's memory, sent, framed and taken apart again (2 ms of a heavy frame of stage 2 on the DE10).
   ika_ta_easy_ok: 1 when the decoder is between parameters and its polygon is of that kind (asked once a chunk);
   e: the vertex buffer's entry (x, y, 1/w, the intensity). */
int ika_ta_easy_ok(int tex)
{
    return have == 0 && g.valid && !g.modvol && !g.sprite && g.col_type != 1 && !g.volume && !g.uv16 &&
           (g.textured != 0) == (tex != 0);
}

unsigned ika_ta_stat_easy;              /* corners taken this way (the run's count: lib.c prints it) */
void ika_ta_easy_corner(const uint32_t *e, float u, float v, int tex, int end)
{
    ika_ta_stat_chunks++;
    ika_ta_stat_easy++;
    if (nsv == 0) {
        memset(first_raw, 0, sizeof first_raw);
        first_raw[0] = 0xE0000000u; first_raw[1] = e[0]; first_raw[2] = e[1]; first_raw[3] = e[2]; first_raw[6] = e[3];
    }
    if (nsv < MAXV) {
        RD_VTX *o = &sv[nsv++];
        float i0 = f(e[3]);
        o->x = f(e[0]); o->y = f(e[1]); o->z = f(e[2]);
        o->u = u; o->v = v;             /* (0 and 0 without a texture) */
        if (g.col_type == 0) {          /* a packed colour: the word is the base, the block's next word the offset */
            float i1 = i0 - 1.0f;
            uint32_t w7;
            memcpy(&w7, &i1, 4);
            o->base = e[3];
            o->offset = tex ? w7 : 0;
        } else {
            o->base = pack4(g.face[0], g.face[1] * i0, g.face[2] * i0, g.face[3] * i0);
            if (tex) {
                float i1 = i0 - 1.0f;
                o->offset = pack4(g.foff[0], g.foff[1] * i1, g.foff[2] * i1, g.foff[3] * i1);
            } else {
                o->offset = 0;
            }
        }
    }
    if (end) flush_strip();
}

/* The same for the multi-light writer's corners (match/src/nj_cnk_mtex.c): its vertex parameter is two blocks, the second
   the base colour's four floats (alpha, r, g, b) and the offset's; here the screen-vertex entry e (zn, x, y, 1/w, ...),
   u and v, and the colours as the writer makes them: the alpha, and r, g, b of the offset (the base's are each 1.0
   more). Stage 4's and 2's models lit this way were two thirds of what still went block by block through the queue. */
int ika_ta_multi_ok(void)
{
    return have == 0 && g.valid && !g.modvol && !g.sprite && g.col_type == 1 && g.textured && !g.volume && !g.uv16;
}

void ika_ta_multi_corner(const uint32_t *e, float u, float v, float al, float r, float gr, float b, int end)
{
    ika_ta_stat_chunks += 2;
    ika_ta_stat_easy++;
    if (nsv == 0) {
        memset(first_raw, 0, sizeof first_raw);
        first_raw[0] = 0xE0000000u; first_raw[1] = e[1]; first_raw[2] = e[2]; first_raw[3] = e[3];
    }
    if (nsv < MAXV) {
        RD_VTX *o = &sv[nsv++];
        o->x = f(e[1]); o->y = f(e[2]); o->z = f(e[3]);
        o->u = u; o->v = v;
        o->base = pack4(al, r + 1.0f, gr + 1.0f, b + 1.0f);
        o->offset = pack4(al, r, gr, b);
    }
    if (end) flush_strip();
}

/* And for Ninja's 2D textured vertices (match/src/nj_draw2d.c's njDrawTexture2DExSetData: the bullets, the sparks,
   the sprites, 190 quads a frame of stage 4): count vertices of x, y, 1/w, u, v and a packed colour, a strip, as
   process_vertex takes their blocks (the offset colour 0) */
int ika_ta_packed_ok(void)
{
    return have == 0 && g.valid && !g.modvol && !g.sprite && g.col_type == 0 && g.textured && !g.volume && !g.uv16;
}

void ika_ta_packed_strip(const uint32_t *v, int count)
{
    int i;
    strip_tested = 0;
    ika_ta_stat_chunks += (unsigned)count;
    ika_ta_stat_easy += (unsigned)count;
    for (i = 0; i < count; i++, v += 6) {
        if (nsv == 0) {
            memset(first_raw, 0, sizeof first_raw);
            first_raw[0] = 0xE0000000u;
            memcpy(first_raw + 1, v, 6 * sizeof *v);
        }
        if (nsv < MAXV) {
            RD_VTX *o = &sv[nsv++];
            o->x = f(v[0]); o->y = f(v[1]); o->z = f(v[2]);
            o->u = f(v[3]); o->v = f(v[4]);
            o->base = v[5];
            o->offset = 0;
        }
    }
    flush_strip();
}

/* ---- the port's own library (port/own, OWNLIB_PLAN.md) ---- */
/* The state a polygon's four words make (the control word, ISP, TSP and texture word, as a global parameter carries
   them), the way process_global and make_state make it for the stream; kept by its words for the frame (a model's
   pieces ask for a few states over and over). The pointer holds until the next call. */
const RD_STATE *ika_ta_own_state(uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw)
{
    static struct { uint32_t w[4], gen, epoch; RD_STATE st; } kept[64];
    uint32_t h = (pcw * 0x9E3779B1u ^ isp * 0x85EBCA77u ^ tsp * 0xC2B2AE3Du ^ tcw * 0x27D4EB2Fu) >> 26;
    __typeof__(kept[0]) *k = &kept[h];
    if (k->gen != vram_gen || k->epoch != ctex_epoch || k->w[0] != pcw || k->w[1] != isp || k->w[2] != tsp || k->w[3] != tcw) {
        __typeof__(g) was = g;
        g.pcw = pcw, g.isp = isp, g.tsp = tsp, g.tcw = tcw;
        g.list = pcw >> 24 & 7;
        g.textured = pcw >> 3 & 1;
        g.offset = g.textured && (pcw >> 2 & 1);
        make_state();
        k->st = g.st;
        g = was;
        k->w[0] = pcw, k->w[1] = isp, k->w[2] = tsp, k->w[3] = tcw, k->gen = vram_gen, k->epoch = ctex_epoch;
    }
    return &k->st;
}

/* a strip of the own library's, given to rd as the stream's are (flush_strip); tested: its maker left out the
   triangles that are not to be drawn (RD_S_TESTED) */
unsigned ika_ta_stat_own;               /* corners taken this way */
void ika_ta_own_strip(const RD_STATE *s, const RD_VTX *v, int n, int tested)
{
    extern int rd_strip_tested;
    if (n < 3) return;
    sum_strip(s, v, n, tested, 0);
    rd_strip_tested = tested;
    {
        RD_VTX wide[8];
        rd_strip(s, hud_wide(v, n, wide), n);
    }
    rd_strip_tested = 0;
    ika_ta_stat_own += (unsigned)n;
    ika_ta_stat_strips++;
    ika_ta_stat_frame_strips++;
}

/* a quad of the own library's (a line's segment), as a sprite of the stream's is given */
void ika_ta_own_quad(const RD_STATE *s, const RD_VTX *q)
{
    sum_strip(s, q, 4, 0, 1);
    {
        RD_VTX wide[8];
        rd_quad(s, hud_wide(q, 4, wide));
    }
    ika_ta_stat_own += 4;
    ika_ta_stat_strips++;
    ika_ta_stat_frame_strips++;
}

/* a chunk's whole parameter in chunks, from its first word */
static int param_chunks(const uint32_t *w)
{
    int type = w[0] >> 29;
    switch (type) {
    case P_POLY:
        if (w[0] >> 24 & 1) return 1;                          /* a modifier volume's (lists 1, 3) is one chunk */
        if (w[0] >> 6 & 1) return 2;                           /* two volumes */
        /* intensity with an offset colour, textured: 64 bytes (untextured, the offset bit is ignored: 32; taking 64
           ate the strip's first vertex as the header's second half and read its x, y, z as the face colour: the
           tutorial's joystick and other untextured intensity models were drawn yellow) */
        return (w[0] >> 4 & 3) == 2 && (w[0] >> 3 & 1) && (w[0] >> 2 & 1) ? 2 : 1;
    case P_VERTEX:
        if (g.modvol) return 1;
        if (g.sprite) return 2;
        if (g.textured && (g.col_type == 1 || g.volume)) return 2;
        return 1;
    default: return 1;
    }
}

static void process(const uint32_t *w)
{
    int type = w[0] >> 29;
    switch (type) {
    case P_END:
        flush_strip();
        g.valid = 0;
        break;
    case P_CLIP: case P_OBJ: break;
    case P_POLY: case P_SPRITE: process_global(w, type); break;
    case P_VERTEX: process_vertex(w); break;
    default: break;
    }
}

void ika_ta_feed(const uint32_t w[8])
{
    ika_ta_stat_chunks++;
    ika_ta_stat_feeds++;
    ika_video_begin();
    if (have == 0) {
        memcpy(buf, w, 32);
        want = param_chunks(buf);
        have = 1;
    } else {
        memcpy(buf + 8 * have, w, 32);
        have++;
    }
    if (have >= want) { process(buf); have = 0; }
}

void ika_ta_frame(void)
{
    nsv = 0; have = 0; g.valid = 0;
    ika_ta_stat_last_render_strips = ika_ta_stat_frame_strips;
    ctex_epoch++;                       /* the frame's textures may now be given up (get_texture's ctex_slot) */
    {   /* the frame before is drawn (mister_gl_draw waited for it): what it was drawing from may go */
        int i;
        for (i = 0; i < nlate_free; i++) free(late_free[i]);
        nlate_free = 0;
    }
    ika_ta_stat_frame_strips = 0;
}

/* ---- the store queues ---- */
static uint32_t sq_buf[2][8] __attribute__((aligned(32)));
static uint32_t sq_dest[2];
static uint32_t sq_addr[2];            /* the queue address each buffer was last given for (ika_sq_addr) */
static unsigned sq_area[2] = { 0x10, 0x10 };

void ika_sq_area(int sq, unsigned area) { sq_area[sq & 1] = area; }

/* SQ_PTR(addr): a store-queue address (0xE0000000-0xE3FFFFFF: bit 5 picks SQ0 or SQ1, bits 25-5 the destination) gets
   the queue's own 8 words. Anything else is memory the game writes its blocks in, in place (the vertex buffers that
   Kamui's kmBeginPass hands out, each vertex block 32 bytes after the one before, as Ninja's draw code steps them):
   the block itself, then sent as it is. */
unsigned int *ika_sq_ptr(unsigned int addr)
{
    int q;
    if ((addr & 0xFC000000u) != 0xE0000000u) return (unsigned int *)(uintptr_t)addr;
    q = addr >> 5 & 1;
    sq_dest[q] = addr & 0x03FFFFE0u;
    sq_addr[q] = addr & ~31u;
    return sq_buf[q];
}

unsigned int ika_sq_addr(const volatile void *p, int n)
{
    const volatile uint32_t *w = p;
    int q;
    for (q = 0; q < 2; q++)
        if (w >= sq_buf[q] && w <= sq_buf[q] + 8)
            return sq_addr[q] + (unsigned)((w - sq_buf[q]) + n) * 4u;
    return (unsigned)(uintptr_t)(w + n);
}

void ika_sq_send(const void *p)
{
    int q;
    if (((uint32_t)(uintptr_t)p & 0xFC000000u) == 0xE0000000u) {
        /* the queue by its own address (pref on the address the C wrote through SQ_PTR: the code keeps the address,
           not the buffer): that queue's buffer */
        q = (uint32_t)(uintptr_t)p >> 5 & 1;
        p = sq_buf[q];
    }
    q = (const uint32_t *)p == sq_buf[1];
    if (!q && (const uint32_t *)p != sq_buf[0]) {      /* a block of the game's own: 32 bytes of the stream */
        ika_ta_feed(p);
        return;
    }
    if (sq_area[q] == 0x10) {
        /* Ninja's njSqAddress makes a store-queue address from where the block is to go: main RAM 0x0C... as 0xE0...
           and 0x0D... as 0xE1..., the TA's polygon FIFO 0x10... as 0xE2...; Kamui's QACR registers send each queue
           to that area. So bits 25-24 of the queue's address choose: 00 and 01 main RAM (the vertex buffers Ninja
           fills and sends later), 10 and 11 the TA */
        if (sq_dest[q] < 0x02000000u) {
            memcpy((void *)(uintptr_t)(0x8C000000u + sq_dest[q]), sq_buf[q], 32);
            sq_dest[q] += 32;
        } else {
            ika_ta_feed(sq_buf[q]);
        }
    } else {                                            /* texture memory, its offset in the queue's address */
        ika_vram_write(sq_dest[q], sq_buf[q], 32);
        sq_dest[q] += 32;
    }
}

/* ---- a test through the decoder: a twiddled RGB565 texture and a quad of it, a gouraud strip, a sprite ---- */
static void put_chunk(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t ff, uint32_t gg, uint32_t h)
{
    uint32_t *p = ika_sq_ptr(0xE0000000u);
    p[0] = a; p[1] = b; p[2] = c; p[3] = d; p[4] = e; p[5] = ff; p[6] = gg; p[7] = h;
    ika_sq_send(p);
}
static uint32_t F(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }
static void vtx(float x, float y, float z, float u, float v, uint32_t base, int eos)
{
    put_chunk(7u << 29 | (eos ? 1u << 28 : 0), F(x), F(y), F(z), F(u), F(v), base, 0);
}

void ika_ta_selftest(void)
{
    uint16_t tex[64 * 64];
    int x, y;
    uint32_t tcw, isp, tsp;
    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++) {
            int chk = (x >> 3 ^ y >> 3) & 1;
            uint16_t c = chk ? 0xFFFF : (uint16_t)((x >> 1) << 11 | (y) << 5 | 31);
            /* twiddle: bits of x and y interleaved, y in the even bits */
            tex[spread((uint32_t)y) | spread((uint32_t)x) << 1] = c;
        }
    ika_ta_frame();
    ika_vram_write(0x100000, tex, sizeof tex);
    ika_sq_area(0, 0x10);
    tcw = 1u << 27 | 0x100000 / 8;          /* RGB565, twiddled, at 1 MB */
    isp = 7u << 29 | 0 << 27;               /* depth: always, no culling, z write */
    tsp = 1u << 29 | 0u << 26 | 1u << 6 | 3u << 3 | 3u;   /* source one, dest zero, modulate, 64 x 64 */
    /* opaque list: a textured polygon (PCW: list 0, texture, gouraud, packed colour) */
    put_chunk(4u << 29 | 0u << 24 | 1 << 3 | 1 << 1, isp, tsp, tcw, 0, 0, 0, 0);
    vtx(80, 60, 1, 0, 0, 0xFFFFFFFF, 0);
    vtx(272, 60, 1, 1, 0, 0xFFFFFFFF, 0);
    vtx(80, 252, 1, 0, 1, 0xFFFFFFFF, 0);
    vtx(272, 252, 1, 1, 1, 0xFFFFFFFF, 1);
    /* a gouraud strip, no texture */
    put_chunk(4u << 29 | 1 << 1, isp, 0, 0, 0, 0, 0, 0);
    vtx(340, 60, 1, 0, 0, 0xFFFF0000, 0);
    vtx(560, 80, 1, 0, 0, 0xFF00FF00, 0);
    vtx(360, 260, 1, 0, 0, 0xFF0000FF, 0);
    vtx(580, 280, 1, 0, 0, 0xFFFFFF00, 1);
    put_chunk(0, 0, 0, 0, 0, 0, 0, 0);          /* end of the opaque list */
    /* a translucent sprite over them: alpha 0.5 white */
    put_chunk(5u << 29 | 2u << 24 | 1 << 1, isp, 4u << 29 | 5u << 26 | 1 << 20, 0, 0x80FFFFFF, 0, 0, 0);
    {
        uint32_t *p = ika_sq_ptr(0xE0000000u);
        memset(p, 0, 32); p[0] = 7u << 29 | 1u << 28;
        p[1] = F(200); p[2] = F(200); p[3] = F(2); p[4] = F(440); p[5] = F(200); p[6] = F(2);
        p[7] = F(440);
        ika_sq_send(p);
        p = ika_sq_ptr(0xE0000020u);
        memset(p, 0, 32); p[0] = F(400); p[1] = F(2); p[2] = F(200); p[3] = F(400);
        ika_sq_send(p);
    }
    put_chunk(0, 0, 0, 0, 0, 0, 0, 0);
}

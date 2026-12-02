/* kamui.c: Sega's Kamui2 as the port has it. Ninja (match/src nj_*.c, nu_*.c) calls these; each does what the call
   means for the host, not what the library's code did (it is replaced, not decompiled):
     - the texture memory is ika_vram (8 MB, host/ta.c): kmyAllocateArea gives offsets into it (what the TCW's address
       field, pSurface >> 3, can point at), kmyCopyToTexture copies into it, kmFreeTexture gives them back;
     - the palette RAM is the page the game's own code writes (0xA05F9000, mapped at that address by ika_regs_map):
       it is converted for the decoder (rd_palette) at each render, in the mode kmySetPaletteMode set;
     - the vertex buffers: kmBeginPass fills the KMVERTEXBUFFDESC Ninja keeps at &nj_buf (its pCurrentPtr is the first
       of five list pointers: opaque, opaque modifier, translucent, translucent modifier, punch-through), with host
       memory for each list; Ninja writes its 32-byte parameters there with SQ_PTR/SQ_SEND, and each SQ_SEND feeds the
       TA decoder at once (the lists are told apart by the parameters' own list type, so the order of feeding does not
       matter), so the QACR of the store queues is the polygon FIFO's (ika_sq_area) for the whole run;
     - kmRender draws the lists (rd) into the frame shown at the next njWaitVBlank, then calls the end-of-vertex and
       end-of-render callbacks; kmBeginScene starts a frame's TA state; passes are not drawn separately (one frame, the
       lists as they come: the second pass of a scene would need the first's picture kept);
     - kmSetBackGroundPlane gives the three vertices rd's background plane is made of.
   The Kamui work-area and system-configuration structs are Ninja's own (nj_system.c's NjKmConfig is the real
   KMSYSTEMCONFIGSTRUCT's layout); what Kamui writes into them is written here: the surface descriptions of the frame
   buffers, the vertex buffer description, the callbacks' calls. Return values: KMSTATUS_SUCCESS is 0.
   The status of the hardware is answered as a finished one: a DMA is done when it is asked for, a render when it is
   made. Prototypes and structs from Sega's km2api_*.h, km2strct.h, Kmutil.h, km2enum.h. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>
#include "../render/rd.h"
#include "ta.h"
#include "host.h"
#include "port_sq_host.h"

typedef uint32_t u32;

#define KM_OK 0
#define MAXPASS 8
#define LIST_BYTES (6u << 20)               /* the host memory behind each of a pass's five lists (the real Kamui sends to
                                               the TA as it goes, with no such limit: a frame of the stage's end needs over 1 MB) */

static int kam_verbose = -1;
#define KLOG(...) do { if (kam_verbose) fprintf(stderr, __VA_ARGS__); } while (0)

/* ---- the PowerVR's and the system bus's registers (the page the game's own code reads and writes at 0xA05F....) ---- */
#define REGS_BASE 0xA05F0000u
#define REGS_SIZE 0x00010000u
#define REG(a) (*(volatile u32 *)(uintptr_t)(a))
#define PAL_RAM 0xA05F9000u
#define SB_SBREV 0xA05F689Cu

int ika_regs_map(void)
{
    void *p = mmap((void *)REGS_BASE, REGS_SIZE, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | 0x100000 /* MAP_FIXED_NOREPLACE */, -1, 0);
    if (p != (void *)REGS_BASE) {
        fprintf(stderr, "ika: registers' page at %08X: %s\n", REGS_BASE, strerror(errno));
        return -1;
    }
    /* the system bus's revision, as a NAOMI's (the Holly of the Dreamcast, SB_SBREV: 0x0B): njInitDevice wants its low
       byte to be 10 or more */
    REG(SB_SBREV) = 0x0B;
    return 0;
}

/* ---- the device ---- */
static u32 disp_mode, disp_bpp, disp_dither, disp_aa;
static u32 border_color;
static int blanked;
static float culling;
static int wait_vsync_count;
static void (*cb_palext)(u32 *);
static void (*cb_eor)(void), (*cb_eov)(void), (*cb_hsync)(void);
static u32 hsync_line;
static const void *cur_cfg;

int kmInitDevice(u32 device)
{
    if (kam_verbose < 0) kam_verbose = getenv("IKA_KAMUI") != NULL;
    KLOG("kamui: kmInitDevice(%u)\n", device);
    blanked = 1;
    ika_sq_area(0, 0x10);
    ika_sq_area(1, 0x10);
    return KM_OK;
}

int kmResetRenderer(void)
{
    KLOG("kamui: kmResetRenderer\n");
    return KM_OK;
}

/* the PAL extension's callback is called by kmSetDisplayMode when the mode has the extension (bit 6) */
int kmSetDisplayMode(u32 mode, u32 bpp, u32 dither, u32 aa)
{
    disp_mode = mode; disp_bpp = bpp; disp_dither = dither; disp_aa = aa;
    KLOG("kamui: kmSetDisplayMode(0x%03X, bpp %u, dither %u, aa %u)\n", mode, bpp, dither, aa);
    if ((mode & 0x40) && cb_palext) {
        u32 info[2] = { mode, 0 };       /* KMPALEXTINFO: nDisplayMode in, nPALExtMode out */
        cb_palext(info);
        KLOG("kamui: PAL extension mode %u\n", info[1]);
    }
    return KM_OK;
}
int kmSetPALEXTCallback(void (*f)(u32 *), void *arg) { (void)arg; cb_palext = f; return KM_OK; }
int kmSetEORCallback(void (*f)(void), void *arg) { (void)arg; cb_eor = f; return KM_OK; }
int kmSetEndOfVertexCallback(void (*f)(void), void *arg) { (void)arg; cb_eov = f; return KM_OK; }
int kmSetHSyncCallback(void (*f)(void), void *arg) { (void)arg; cb_hsync = f; return KM_OK; }
int kmSetHSyncLine(u32 line) { hsync_line = line; return KM_OK; }
int kmBlankScreen(u32 on) { blanked = on != 0; return KM_OK; }
int kmSetBorderColor(u32 argb) { border_color = argb; return KM_OK; }
int kmSetCullingRegister(float f) { culling = f; return KM_OK; }
int kmSetWaitVsyncCount(int n) { wait_vsync_count = n; return KM_OK; }

/* the wait for the vertical blank: the port's blank is njWaitVBlank's (the frame count, the pacing); the call is the
   set-up's, its argument the vertex buffer's end */
void kmyWaitVBlank(u32 arg) { (void)arg; }

/* ---- the work area (KMWORKAREASIZE: 11 inputs, then the texture structs, the small VQ structs, the area's bytes) ---- */
int kmuCalculateKamuiWorkareaSize(u32 *w)
{
    u32 ntex = w[2], nsvq = 0, i;
    for (i = 3; i <= 10; i++) nsvq += w[i];
    w[11] = ntex;
    w[12] = nsvq;
    w[13] = (0x400 + ntex * 0x40 + nsvq * 0x40 + 0x1F) & ~0x1Fu;
    return KM_OK;
}

/* ---- texture memory: first fit from the bottom, or from the top, in blocks of 32 bytes (2 KB with the flag
   KM_CONFIGFLAG_ALIGN_TEXTURE_2K_BOUNDARY: the first argument of kmyAllocateArea) ---- */
#define MAXBLK 8192
static struct blk { u32 off, size; } used[MAXBLK];      /* sorted by offset */
static int nused;
static u32 tex_lo = 0x1000, tex_hi = IKA_VRAM_SIZE;

static int tex_find(u32 size, u32 align, int top, u32 *out)
{
    u32 lo = tex_lo, hi, best = 0;
    int i, found = 0;
    for (i = 0; i <= nused; i++) {
        u32 a = lo, e = i < nused ? used[i].off : tex_hi;
        a = (a + align - 1) & ~(align - 1);
        if (e >= a && e - a >= size) {
            u32 pos = top ? ((e - size) & ~(align - 1)) : a;
            if (pos >= a) { best = pos; found = 1; if (!top) break; }
        }
        if (i < nused) lo = used[i].off + used[i].size;
        (void)hi;
    }
    if (found) *out = best;
    return found;
}

static int tex_alloc(u32 size, u32 align, int top, u32 **pp)
{
    u32 off;
    int i;
    size = (size + 31) & ~31u;
    if (size == 0 || nused == MAXBLK || !tex_find(size, align, top, &off)) {
        KLOG("kamui: texture memory: no room for %u bytes\n", size);
        return 3;                           /* KMSTATUS_NOT_ENOUGH_MEMORY, as Ninja's check for the callback has it */
    }
    for (i = nused; i > 0 && used[i - 1].off > off; i--) used[i] = used[i - 1];
    used[i].off = off; used[i].size = size;
    nused++;
    *pp = (u32 *)(uintptr_t)off;            /* the surface's address: an offset in texture memory */
    return KM_OK;
}

/* kmyAllocateArea(flag, size, &pSurface): a plain texture's area */
int kmyAllocateArea(u32 flag, u32 size, u32 **pp) { return tex_alloc(size, flag ? 2048 : 32, 0, pp); }

/* kmtex_ConfirmSmallVQ(surface, width, &p, type, &q): the bytes a small VQ texture needs: the 2 KB codebook slot, then
   the index (one byte for each 2 x 2 texels, and the smaller levels of a mipmap in a third more); kmyAllocateSmallVQArea
   takes that as its second argument */
int kmtex_ConfirmSmallVQ(u32 *s, u32 width, u32 **pp, u32 type, u32 **q)
{
    u32 w = s[3], h = s[4], index;
    (void)pp; (void)q; (void)type;
    if (w == 0) w = width;
    if (h == 0) h = w;
    index = w * h / 4;
    if (s[6] & 0x80000000u) index += index / 3 + 16;
    return (int)(0x800 + index);
}
int kmyAllocateSmallVQArea(u32 flag, int size, u32 **pp)
{
    if (size <= 0) return 1;
    return tex_alloc((u32)size, flag ? 2048 : 32, 0, pp);
}

/* the texture memory for the port's own library (port/own/own_tex.c): size bytes taken (where they are, or 0xFFFFFFFF
   when there is no room), and the bytes at off given back */
u32 ika_tex_take(u32 size)
{
    u32 *p;
    return tex_alloc(size, 32, 0, &p) == KM_OK ? (u32)(uintptr_t)p : 0xFFFFFFFFu;
}
void ika_tex_give(u32 off)
{
    int i;
    for (i = 0; i < nused; i++)
        if (used[i].off == off) {
            for (; i + 1 < nused; i++) used[i] = used[i + 1];
            nused--;
            return;
        }
}

/* kmFreeTexture(surface): the surface's pSurface (word 7) is given back */
int kmFreeTexture(u32 *s)
{
    ika_tex_give(s[7]);
    return KM_OK;
}

/* ika_tex_live(off, n): the n bytes at texture-memory offset off lie in an allocated block (the decoder's check) */
int ika_tex_live(u32 off, u32 n)
{
    int i;
    for (i = 0; i < nused; i++)
        if (off >= used[i].off && off + n <= used[i].off + used[i].size) return 1;
    return 0;
}

/* kmGetFreeTextureMem (Ninja reaches it through 8C030580): the free bytes in all, and the largest block */
int FUN_8c030580(u32 *total, u32 *maxblk)
{
    u32 lo = tex_lo, t = 0, m = 0;
    int i;
    for (i = 0; i <= nused; i++) {
        u32 e = i < nused ? used[i].off : tex_hi;
        if (e > lo) { t += e - lo; if (e - lo > m) m = e - lo; }
        if (i < nused) lo = used[i].off + used[i].size;
    }
    *total = t; *maxblk = m;
    return KM_OK;
}

/* the copy into texture memory (Kamui's goes through the store queues to texture memory: QACR set for it and back) */
void kmyCopyToTexture(char *dst, const char *src, u32 count, u32 flag)
{
    (void)flag;
    ika_vram_write((u32)(uintptr_t)dst, src, count);
}
void kmyRequestCallback(int n) { KLOG("kamui: callback requested (%d)\n", n); }

/* ---- the palette RAM ---- */
static int pal_mode;
static u32 pal_shadow[1024];
static int pal_dirty = 1;

void kmySetPaletteMode(u32 mode)
{
    if ((int)mode != pal_mode) pal_dirty = 1;
    pal_mode = (int)mode;
}

/* the page's entries into the decoder's palette (what changed, or all of them when the mode did) */
static void pal_sync(void)
{
    int i;
    volatile u32 *ram = (volatile u32 *)(uintptr_t)PAL_RAM;
    for (i = 0; i < 1024; i++) {
        u32 v = ram[i];
        if (v != pal_shadow[i] || pal_dirty) {
            pal_shadow[i] = v;
            ika_pal_write((unsigned)i, v, pal_mode);
        }
    }
    pal_dirty = 0;
}

/* ---- the system configuration (KMSYSTEMCONFIGSTRUCT, as nj_system.c's NjKmConfig lays it out) ---- */
typedef struct {
    u32 **pCurrentPtr;                  /* the only member of the description Ninja's C has (nj_buf) */
} KMVBD;

typedef struct {
    u32 dwSize, flags;
    u32 **ppSurfaceDescArray;
    u32 nNumOfFrameBuffer, nStripBufferHeight;
    u32 nTextureMemorySize, nNumOfTextureStruct, nNumOfSmallVQStruct;
    u32 *pTextureWork;
    KMVBD *pBufferDesc;
    u32 nNumOfVertexBank;
    u32 *pVertexBuffer;
    u32 nVertexBufferSize, nPassDepth;
    u32 pass[MAXPASS][14];
} KMCFG;

static u32 *list_base[MAXPASS][5];      /* host memory, 32-byte aligned, behind each list of each pass */
static u32 *list_ptr[MAXPASS][5];       /* the pointers Ninja moves (pCurrentPtr points at the current pass's row) */
static int cur_pass, scene_open;

static u32 *list_mem(int pass, int list)
{
    if (!list_base[pass][list]) {
        /* the list, then a page no one may touch: a list that overruns stops there (a fault with its call chain),
           not in whatever the host has next (it once wrote over the C library's own thread block) */
        uint8_t *p = mmap(0, LIST_BYTES + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) { fprintf(stderr, "ika: no memory for the lists\n"); exit(1); }
        mprotect(p + LIST_BYTES, 4096, PROT_NONE);
        list_base[pass][list] = (u32 *)p;
    }
    return list_base[pass][list];
}

static void pass_reset(int pass, KMVBD *d)
{
    int l;
    static int trace = -1;
    static uint32_t most;
    if (trace < 0) trace = getenv("IKA_TRACE") != NULL;
    for (l = 0; trace && l < 5; l++)
        if (list_base[pass][l] && list_ptr[pass][l]) {
            uint32_t used = (uint32_t)((uintptr_t)list_ptr[pass][l] - (uintptr_t)list_base[pass][l]);
            if (used > most && used < LIST_BYTES) {
                most = used;
                fprintf(stderr, "kamui: the most a list has held: %u bytes (pass %d, list %d, frame %d)\n", (unsigned)used,
                        pass, l, ika_frame_count);
            }
        }
    for (l = 0; l < 5; l++) list_ptr[pass][l] = list_mem(pass, l);
    d->pCurrentPtr = list_ptr[pass];
    cur_pass = pass;
}

int kmSetSystemConfiguration(KMCFG *c)
{
    KMVBD *d = c->pBufferDesc;
    u32 texsz = c->nTextureMemorySize;
    int i;
    cur_cfg = c;
    KLOG("kamui: kmSetSystemConfiguration: flags %08X, %u frame buffers, texture memory %u (0x%X), %u texture structs, "
         "%u small VQ, %u banks, vertex buffer %p size 0x%X, %u passes, display 0x%03X bpp %u\n",
         c->flags, c->nNumOfFrameBuffer, texsz, texsz, c->nNumOfTextureStruct, c->nNumOfSmallVQStruct,
         c->nNumOfVertexBank, (void *)c->pVertexBuffer, c->nVertexBufferSize, c->nPassDepth, disp_mode, disp_bpp);
    /* the texture memory: the game's nTextureMemorySize (2 MB: main.c's 0x80000 words) is what it expects to use, but its
       banks (COMDAT, then MDSEL) need 2.05 MB together (the mode select's load found no room for its 32 KB at the 2 MB
       edge, so its texture list stayed raw and njSetTextureNum crashed on it); the real Kamui has the rest of the 8 MB
       VRAM past the frame buffers and the TA's lists. The port's are elsewhere (the frame buffers are past the VRAM, below),
       so all of it is the texture pool. */
    (void)texsz;
    tex_hi = IKA_VRAM_SIZE;
    /* the frame buffers' surface descriptions: NJS_TEXSURFACE's words, pSurface (word 7) the buffer's offset (past the
       textures: the port draws elsewhere) */
    for (i = 0; c->ppSurfaceDescArray && i < (int)c->nNumOfFrameBuffer && i < 4; i++) {
        u32 *sd = c->ppSurfaceDescArray[i];
        if (!sd) continue;
        sd[0] = 0; sd[1] = 16; sd[2] = 0; sd[3] = 640; sd[4] = 480; sd[5] = 640 * 480 * 2; sd[6] = 0;
        sd[7] = IKA_VRAM_SIZE + (u32)i * 640 * 480 * 2;
    }
    /* the vertex buffer description is the 32 bytes at &nj_buf in the arcade, but Ninja's C declares only its first word
       there (pCurrentPtr: the host's variables around it are others), so that is the one word written */
    if (d) pass_reset(0, d);
    if (c->flags & 0x20) wait_vsync_count = 0;
    return KM_OK;
}

/* kmGetSystemMetrics(&m): what the flags in word 0 ask for; nothing is pending here, so the fields stay as they were
   given */
int kmGetSystemMetrics(u32 *m) { (void)m; return KM_OK; }

/* ---- DMA: done when asked ---- */
static void (*dma_cb)(u32);
static u32 dma_req;
static struct { u32 count, dst, src, kind; } dma_pend;

int kmyQueryFinishDMA(u32 req) { (void)req; return 0; }
u32 kmyGetDMAHANDLE(u32 n) { return n; }
/* kmySetLocal32DMA(handle, count, dst, src, flag): main memory to texture memory (the 32-bit area): count in bytes */
void kmySetLocal32DMA(u32 handle, int count, u32 dst, u32 src, u32 flag)
{
    (void)handle; (void)flag;
    dma_pend.count = (u32)count; dma_pend.dst = dst; dma_pend.src = src; dma_pend.kind = 1;
    KLOG("kamui: kmySetLocal32DMA(%d bytes? to %08X from %08X)\n", count, dst, src);
}
void kmySetTextureDMA(u32 handle, u32 arg, int count, u32 src)
{
    (void)handle; (void)arg;
    dma_pend.count = (u32)count; dma_pend.dst = arg; dma_pend.src = src; dma_pend.kind = 2;
    KLOG("kamui: kmySetTextureDMA(arg %08X, %d, from %08X)\n", arg, count, src);
}
void FUN_8c03abe0(u32 handle, void (*done)(u32)) { (void)handle; dma_cb = done; }
u32 kmyRequestDMA(u32 handle)
{
    if (dma_pend.kind == 1 && dma_pend.count)
        ika_vram_write(dma_pend.dst, (const void *)(uintptr_t)dma_pend.src, dma_pend.count);
    dma_pend.kind = 0;
    if (dma_cb) { void (*f)(u32) = dma_cb; dma_cb = 0; f(handle); }
    return ++dma_req;
}
u32 FUN_8c037c00(u32 a) { (void)a; return 0; }
void kmiSetDMAControl(u32 n, u32 on) { (void)n; (void)on; }

/* ---- scenes, passes, the render ---- */
int kmBeginScene(void *cfg)
{
    (void)cfg;
    ika_video_begin();
    scene_open = 1;
    return KM_OK;
}

/* kmBeginPass(&desc): the first pass's lists, rewound */
int kmBeginPass(KMVBD *d)
{
    pass_reset(0, d);
    return KM_OK;
}

/* kmContinuePass(&desc): the next pass's lists */
int kmContinuePass(KMVBD *d)
{
    int p = cur_pass + 1;
    if (p >= MAXPASS) p = MAXPASS - 1;
    pass_reset(p, d);
    return KM_OK;
}

int kmEndPass(KMVBD *d) { (void)d; return KM_OK; }

/* kmRender(flip): the scene's lists are in; draw them, then the callbacks the end of the vertex lists and the end of the
   render would have called. The render's number is returned (positive: launched) */
int kmRender(u32 flip)
{
    static int id;
    (void)flip;
    pal_sync();
    ika_video_render();
    if (cb_eov) cb_eov();
    if (cb_eor) cb_eor();
    return ++id;
}

int kmEndScene(void *cfg)
{
    (void)cfg;
    scene_open = 0;
    return KM_OK;
}

extern void ika_ta_sum_other(const void *p, unsigned n);    /* (ta.c: IKA_STRIPSUM) */
/* ---- the background plane: the three vertices (32-byte blocks: header, x, y, z, u, v, base, offset) ---- */
static u32 bg_rs[36];
int kmSetBackGroundRenderState(u32 *rs) { memcpy(bg_rs, rs, sizeof bg_rs); return KM_OK; }
int kmSetBackGroundPlane(u32 **v, int type, int size)
{
    float xyz[3][3];
    u32 col[3];
    int i;
    (void)type; (void)size;
    for (i = 0; i < 3; i++) {
        memcpy(&xyz[i][0], &v[i][1], 4);
        memcpy(&xyz[i][1], &v[i][2], 4);
        memcpy(&xyz[i][2], &v[i][3], 4);
        col[i] = v[i][6];
    }
    ika_ta_sum_other(xyz, sizeof xyz);
    ika_ta_sum_other(col, sizeof col);
    ika_video_background(xyz, col);
    KLOG("kamui: background plane (%g,%g) (%g,%g) (%g,%g) colours %08X %08X %08X\n", xyz[0][0], xyz[0][1], xyz[1][0],
         xyz[1][1], xyz[2][0], xyz[2][1], col[0], col[1], col[2]);
    return KM_OK;
}

/* ---- njInitDevice (8C05B4D6), Ninja's own, not in the game's C: what match/try/nj_init_device.c does. The
   register at 0xA05F689C is the system bus's revision (SB_SBREV), which a NAOMI (the same Holly as the Dreamcast)
   answers with 0x0B; the code wants its low byte to be 10 or more. ---- */
extern u32 nj_inited, nj_in_frame;
extern void njInitGlobal(void);
extern void njSetBorderColor(u32 color);

void njInitDevice(void)
{
    u32 v = *(volatile u32 *)(uintptr_t)SB_SBREV;

    if ((v & 0xFF) < 10) {
        void (*go)(void);
        njSetBorderColor(0xFFFF6600);
        go = *(void (**)(void))(uintptr_t)0x8C0DA6EC;      /* _NJ_GO_TO_LOOP: a routine's address, called */
        go();
    }
    kmInitDevice(0);
    njInitGlobal();
    nj_inited = 0;
    nj_in_frame = 0;
}

/* ---- fog: what Ninja's fog routines (nj_3d_fog.c, nj_fade.c) hand Kamui, given to the renderer's fog registers. The
   real Kamui keeps each in its state for the next render (8C033960 kmSetFogDensity: the FOG_DENSITY register's value,
   a 1.7 mantissa in bits 8-15 over a signed exponent in bits 0-7); the renderer takes them the same way ---- */
int kmSetFogDensity(u32 density) { ika_ta_sum_other(&density, sizeof density); rd_fog_density(density); return KM_OK; }
/* the table fog's colour (a packed ARGB) */
int kmSetFogTableColor(u32 argb) { ika_ta_sum_other(&argb, sizeof argb); rd_fog_color(argb); return KM_OK; }
/* the table: 128 floats, 1.0 no fog and 0.0 all fog, by the depth's exponent and mantissa */
int kmSetFogTable(float *table) { ika_ta_sum_other(table, 128 * sizeof *table); rd_fog_table(table); return KM_OK; }

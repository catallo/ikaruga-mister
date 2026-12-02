/* nj_frame.c: Ninja's per-frame calls: njStartDraw (the frame's first DMA, the scene's start, the first pass and the
   context), njRender (the pass's end, Kamui's render and end of scene, the texture DMA), the passes (njBeginPass,
   njEndPass), the CH0 DMA mode, the punch-through mode and the current context. Kamui's routines are called, not
   decompiled. The timer and the DMA callback are the SDK's and Kamui's. The globals are defined in nj_system.c. */
#include "sdk.h"
#include "nj_draw2d.h"

typedef void (*NjCallback)(void);
extern NjCallback _nj_start_function_;      /* 8C0DA484 (names_sdk) */
extern NjCallback _nj_render_function_;     /* 8C0DA488 */

/* nj_system.c's globals: the Kamui configuration (0x1F8 bytes: its flags are word 1), the DMA blocks and the rest */
extern Uint32 nj_km_config[126];
extern Uint32 *nj_blk_pp[2];
extern Uint32 nj_tmr_render, nj_tmr_start, nj_punch_mode, nj_dma_req, nj_dma_val;
extern Uint32 nj_dma_mode, nj_dma_dst, nj_dma_src;
extern Sint32 nj_dma_count;
extern Uint32 nj_tex_dma_arg, nj_tex_dma_req, nj_in_frame, nj_npasses, nj_pass_cur;
extern Uint32 *nj_pass_ptr;
extern Uint32 nj_pass_sizes[40];
extern Uint32 nj_contexts[72];

/* this file's routines, called before their definitions */
void njBeginPass(void);
void njEndPass(void);
void njSetCH0DMAMode(Int on);
void njSetPunchThroughMode(Int mode);
void njSetCurrentContext(Int n);

/* Kamui, the SDK's timer and the Kamui DMA callback, as they are called here */
void kmGetSystemMetrics(NJS_SYSTEMMETRICS *sysm);
Sint32 kmyQueryFinishDMA(Uint32 req);
Uint32 kmyGetDMAHANDLE(Uint32 n);
void kmySetLocal32DMA(Uint32 handle, Sint32 count, Uint32 dst, Uint32 src, Uint32 flag);
void FUN_8c03abe0(Uint32 handle, NjCallback done);
Uint32 kmyRequestDMA(Uint32 handle);
void kmBeginScene(void *cfg);
void kmBeginPass(Uint32 **buf);
void kmContinuePass(Uint32 **buf);
void kmEndPass(Uint32 **buf);
Sint32 kmRender(Uint32 flags);
void kmEndScene(void *cfg);
void kmySetTextureDMA(Uint32 handle, Uint32 arg, Sint32 count, Uint32 src);
void kmiSetDMAControl(Uint32 n, Uint32 on);
Uint32 FUN_8c037c00(Uint32 a);
Uint32 syTmrGetCount(void);

/* 8C05BDF4: the DMA's done callback (Kamui passes its argument on): its result is kept (nj_dma_val) */
void nj_dma_done(Uint32 a)
{
    nj_dma_val = FUN_8c037c00(a);
}

/* 8C05BE70: the frame's start. On the frame's first call: the start callback, and when there is a DMA (nj_dma_count
   is not 0) the sizes from Kamui's metrics (the block the frame's DMA reads from depends on the metrics' word at
   0x1A8), the wait for the texture DMA to finish, the CH0 mode, the DMA itself and its done callback. Then the scene
   starts and the first pass begins; on the frame's first call the context is set, the timer kept and the counts
   cleared. */
void njStartDraw(void)
{
    NJS_SYSTEMMETRICS sysm;
    Sint32 r;
    Uint32 handle;
    Sint32 which;

    if (nj_in_frame == 0) {
        if (_nj_start_function_ != 0)
            (*_nj_start_function_)();
        if (nj_dma_count != 0) {
            sysm.flags = 8;
            kmGetSystemMetrics(&sysm);
            do {
                r = kmyQueryFinishDMA(nj_tex_dma_req);
            } while (r == 0x100);
            if (sysm.Reserved[0] == 0)
                which = (Sint32)nj_blk_pp[0][7];
            else
                which = (Sint32)nj_blk_pp[1][7];
            njSetCH0DMAMode(nj_dma_mode);
            handle = kmyGetDMAHANDLE(2);
            kmySetLocal32DMA(handle, nj_dma_count, nj_dma_dst + which, nj_dma_src, 1);
            FUN_8c03abe0(handle, (NjCallback)nj_dma_done);
            nj_dma_req = kmyRequestDMA(handle);
        }
    }
    kmBeginScene(&nj_km_config);
    njBeginPass();
    if (nj_in_frame == 0) {
        njSetCurrentContext(0);
        nj_tmr_start = syTmrGetCount();
        _nj_calc_vertex_ = 0;
        _nj_calc_polygon_ = 0;
        _nj_draw_polygon_ = 0;
        nj_in_frame = 1;
    }
}

/* 8C05BFB0: the frame's end: the last pass, Kamui's render (its result is returned), the end of the scene (with
   the flag 0x20 set for that call on the first), the texture DMA when there is one, and the render callback. */
Sint32 njRender(void)
{
    Sint32 ret;
    Sint32 r;
    Uint32 handle;

    nj_tmr_render = syTmrGetCount();
    njEndPass();
    ret = kmRender(0);
    if ((nj_km_config[1] & 0x20) == 0) {
        nj_km_config[1] |= 0x20;
        kmEndScene(&nj_km_config);
        nj_km_config[1] &= 0xFFFFFFDF;
    } else {
        kmEndScene(&nj_km_config);
    }
    if (nj_dma_count != 0) {
        do {
            r = kmyQueryFinishDMA(nj_dma_req);
        } while (r == 0x100);
        handle = kmyGetDMAHANDLE(2);
        kmySetTextureDMA(handle, nj_tex_dma_arg, nj_dma_count, nj_dma_src);
        nj_tex_dma_req = kmyRequestDMA(handle);
    }
    nj_in_frame = 0;
    if (_nj_render_function_ != 0)
        (*_nj_render_function_)();
    return ret;
}

/* 8C05C092: starts a pass: the pass counter is 0 and its sizes are the table's first record; Kamui begins it */
void njBeginPass(void)
{
    nj_pass_cur = 0;
    nj_pass_ptr = nj_pass_sizes;
    kmBeginPass(&nj_buf);
}

/* 8C05C0FC: ends the passes: the punch-through mode is cleared, the passes after the current one are continued
   (one less than the count), and Kamui ends the last */
void njEndPass(void)
{
    Sint32 i;

    njSetPunchThroughMode(0);
    for (i = (Sint32)nj_pass_cur; i < (Sint32)nj_npasses - 1; i++)
        kmContinuePass(&nj_buf);
    kmEndPass(&nj_buf);
}

/* 8C05C12E: the CH0 DMA's mode: the control bits 1, 3 and 2 are set (or cleared when on is 0) */
void njSetCH0DMAMode(Int on)
{
    Uint32 v = (on != 0);

    if (on == 0) {
        kmiSetDMAControl(1, 0);
        kmiSetDMAControl(3, 0);
    } else {
        kmiSetDMAControl(1, 1);
        kmiSetDMAControl(3, 1);
    }
    kmiSetDMAControl(2, v);
}

/* 8C05C166: the punch-through mode: when it changes, the buffer record's two buffers (words 2 and 4) swap */
void njSetPunchThroughMode(Int mode)
{
    Uint32 *rec;
    Uint32 t;

    if ((Uint32)mode != nj_punch_mode) {
        rec = nj_buf;
        nj_punch_mode = (Uint32)mode;
        t = rec[2];
        rec[2] = rec[4];
        rec[4] = t;
    }
}

/* 8C055374: the current context is the one given (its 12 words); the PVR parameter block points at it */
void njSetCurrentContext(Int n)
{
    nj_param = nj_contexts + 12 * n;
}

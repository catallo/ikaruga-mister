/* nj_system.c: Ninja's system set-up: njInitSystem (njInitDevice, which reads the hardware at 0xA05F689C, is kept in match/try/nj_init_device.c until the harness has a model of it) (the display mode, the frame's size and bit
   depth, the callbacks), the vertex buffers (njCalcVertexBufferSize, njInitVertexBufferEx), the globals' defaults
   (njInitGlobal, njInitGlobal2, njInitContext), the clip planes (njClipZ), and the small set-up calls they make.
   Kamui's routines (km*) are called, not decompiled. The store queues are not used here; the interrupt mask is
   read and set around the wait for vertical blank (the SH's SR, in inline asm for the game's compiler). The
   globals this file defines are the Ninja's own and the SDK's (names_sdk gives the callbacks' addresses: extern). */
#include "sdk.h"
#include "nj_draw2d.h"

/* the callbacks (njSetEORCallback and the others set them; njInitSystem clears them) */
typedef void (*NjCallback)(void);
extern NjCallback _nj_eor_function_;
extern NjCallback _nj_eov_function_;
extern NjCallback _nj_start_function_;
extern NjCallback _nj_render_function_;
extern NjCallback _nj_hsync_function_;

/* a pass record of the Kamui system configuration (14 words) */
typedef struct NjKmPass {
    Uint32 presort;                 /* +0: the pass is presorted (its bPreSort is not 0) */
    Uint32 unk_04, unk_08;
    Sint32 first_neg;               /* +0xC: the index of the last negative size of the pass, or -1 */
    Float pct[5];                   /* +0x10: each size's share of the vertex space, in per cent */
    Uint32 unk_24[5];
} NjKmPass;

/* the Kamui system configuration: 14 words, then eight pass records; 0x1F8 bytes in all (its word 0 is that) */
typedef struct NjKmConfig {
    Uint32 size;                    /* +0: 0x1F8 */
    Uint32 flags;                   /* +4: the mode flags (nj_tex_flags) */
    Uint32 **pass_pp;               /* +8: the address of nj_blk_pp (8C11EEE4) */
    Uint32 unk_0c;                  /* +0xC: 2 */
    Uint32 unk_10;
    Uint32 tex_mem;                 /* +0x14: the texture memory size, times 4 */
    Uint32 kmu_a;                   /* +0x18: the work area's first size (Kamui's word 11) */
    Uint32 kmu_b;                   /* +0x1C: the work area's second size (Kamui's word 12) */
    void *vbuf;                     /* +0x20: the vertex buffer */
    Uint32 **buf_pp;                /* +0x24: the address of nj_buf (the buffer record's pointer) */
    Uint32 unk_28;                  /* +0x28: 2 */
    Uint32 vbuf_end;                /* +0x2C: the vertex buffer after the work area */
    Sint32 vbuf_free;               /* +0x30: the space left for the vertex data */
    Sint32 npass;                   /* +0x34: the number of passes */
    NjKmPass pass[8];               /* +0x38 */
} NjKmConfig;

/* the work area's size request to Kamui (kmuCalculateKamuiWorkareaSize's struct: 14 words; word 13 is its result) */
typedef struct NjKmuArea {
    Uint32 w[14];
} NjKmuArea;

/* the routine nj_frame.c defines (the current context) */
void njSetCurrentContext(Int n);

/* the globals (the SDK's names where its headers declare them: _nj_screen_, _nj_clip_ ... are NJS_SCREEN and NJS_CLIP
   at 8C11EB08 and 8C11EB38; nj_flags, nj_param, nj_buf are in nj_draw2d.h) */
/* the routines defined further on in this file, and the SDK's Kamui-free helpers called before them */
Uint32 njCalcTexture(Uint32 which);
void njFogMode(Uint32 mode);

/* Kamui and the libraries, as they are called here (the port replaces Kamui) */
void kmInitDevice(Uint32 mode);
void kmResetRenderer(void);
void kmBlankScreen(Uint32 on);
void kmSetBorderColor(Uint32 color);
void kmSetCullingRegister(Float f);
void kmSetDisplayMode(Uint32 mode, Uint32 *frame, Uint32 n, Uint32 flag);
void kmSetPALEXTCallback(void (*f)(Uint32 *), Uint32 a);
void kmSetEORCallback(void (*f)(void), Uint32 a);
void kmSetEndOfVertexCallback(void (*f)(void), Uint32 a);
void kmSetHSyncCallback(void (*f)(void), Uint32 a);
void kmSetHSyncLine(Uint32 line);
void kmSetWaitVsyncCount(Int count);
void kmyWaitVBlank(Uint32 n);
void kmSetSystemConfiguration(void *cfg);
void kmuCalculateKamuiWorkareaSize(NjKmuArea *a);
Uint32 FUN_8c030580(Uint32 *a, Uint32 *b);      /* Kamui's free-size wrapper (njCalcTexture's two sizes) */
Uint32 FUN_8c037c00(void);                      /* Kamui's DMA result (nj_dma_done) */

/* 8C11EB08 onward: the globals this file defines (the SDK's names where its headers have them) */
NJS_SCREEN _nj_screen_;                     /* 8C11EB08: xad, yad, cx, cy, ooxad, ooyad, dist, ax, ay, aspect, w, h */
NJS_CLIP _nj_clip_;                         /* 8C11EB38: f_clip, n_clip, x1, x0, y1, y0, d[2] */
Int _nj_display_mode_;                      /* 8C11EB60: the display mode (njInitSystem's mode, as kept) */
Int _nj_frame_mode_;                        /* 8C11EB64: the frame mode (njInitSystem's frame argument) */
Int _nj_waitvsync_count;                    /* 8C11EB68 */
Uint32 nj_flags;                            /* 8C11EB6C: Ninja's mode flags (njInit3D and njInitGlobal clear them) */
Uint32 *nj_param;                           /* 8C11ECC8: the current context (njSetCurrentContext): the PVR parameter block */
Uint32 *nj_buf;                             /* 8C11ECCC: the buffer record (word 0 the current buffer, 2 and 4 the others) */
Int _nj_frame_size_w;                       /* 8C11EB70: 320 or 640 (and twice that with 0x10000) */
Int _nj_frame_size_h;                       /* 8C11EB74: 240, 480 or the mode's own height */
void *_nj_vertex_buf_;                      /* 8C11EB78 */
Int _nj_calc_vertex_;                       /* 8C11EB7C: the frame's counts, cleared at the first njStartDraw */
Int _nj_calc_polygon_;                      /* 8C11EB80 */
Int _nj_draw_polygon_;                      /* 8C11EB84 */
Uint32 _nj_constant_attr_and_;              /* 8C11EB88 */
Uint32 _nj_constant_attr_or_;               /* 8C11EB8C */
NJS_ARGB _nj_constant_material_;            /* 8C11EB90: 255, 0, 0, 0 (njInit3D) */
Uint32 nj_pal_ext_mode;                     /* 8C11EBA4 */
Uint32 nj_contexts[72];                     /* 8C11EBA8: six contexts of 12 words (njInitContext, njSetCurrentContext) */
NjKmConfig nj_km_config;                    /* 8C11ECEC: the Kamui system configuration, 0x1F8 bytes */
Uint32 *nj_blk_pp[2];                       /* 8C11EEE4: the two DMA blocks (below) */
Uint32 nj_blk_a[8];                         /* 8C11EEEC */
Uint32 nj_blk_b[8];                         /* 8C11EF0C */
Uint32 nj_tmr_render;                       /* 8C11EF2C */
Uint32 nj_tmr_start;                        /* 8C11EF30 */
Uint32 nj_punch_mode;                       /* 8C11EF3C */
Uint32 nj_dma_req;                          /* 8C11EF40 */
Float nj_tiny;                              /* 8C11EF44: 1.5259e-5, set by njInitGlobal */
Uint32 nj_tex_calc;                         /* 8C11EF80 */
Uint32 nj_dma_val;                          /* 8C11EF8C */
Uint32 nj_dma_mode;                         /* 8C11EF90 */
Uint32 nj_dma_dst;                          /* 8C11EF94 */
Uint32 nj_dma_src;                          /* 8C11EF98 */
Sint32 nj_dma_count;                        /* 8C11EF9C */
Uint32 nj_tex_dma_arg;                      /* 8C11EFA0 */
Sint32 nj_frame_bpp;                        /* 8C11EFA4 */
Uint32 nj_inited;                           /* 8C0DA6F0 */
Uint32 nj_in_frame;                         /* 8C0DA6F4 */
Uint32 nj_tex_dma_req;                      /* 8C0DA6F8 */
Uint32 nj_unk_a6a8;                         /* 8C0DA6A8 */
Uint32 nj_mat_a[48];                        /* 8C130A00: the matrix stack, copied from the disc by njInitGlobal */
Uint32 nj_mat_b[48];                        /* 8C130B20 */
Uint32 nj_npasses;                          /* 8C130E80 */
Uint32 nj_pass_cur;                         /* 8C130E84 */
Uint32 *nj_pass_ptr;                        /* 8C130E88 */
Uint32 nj_pass_sizes[40];                   /* 8C130E8C: five sizes a pass, in bytes */

/* 8C02A512: the video kind from the table at 8C0D8230 (when 8C0D8224 is 1): 0 to 2, else -1 */
Uint32 nj_video_kind(void)
{
    if (*(Uint32 *)0x8C0D8224 == 1)
        return *(Uint32 *)0x8C0D8230;
    return 0xFFFFFFFF;
}

/* 8C05B45C: the end-of-render callback, when one is set */
void njEORCallback(void)
{
    if (_nj_eor_function_ != 0)
        (*_nj_eor_function_)();
}

/* 8C05B472: the end-of-vertex callback, when one is set */
void njEOVCallback(void)
{
    if (_nj_eov_function_ != 0)
        (*_nj_eov_function_)();
}

/* 8C05B488: the horizontal sync callback, when one is set */
void njHSyncCallback(void)
{
    if (_nj_hsync_function_ != 0)
        (*_nj_hsync_function_)();
}

/* 8C05B4CE: Kamui's palette-extension callback gets the value njInitSystem computed (its word 1) */
void njPalExtCallbackFunc(Uint32 *p)
{
    p[1] = nj_pal_ext_mode;
}

/* 8C05B444: sets the end-of-render callback */
void njSetEORCallback(NJS_INT_FUNC pFunc)
{
    _nj_eor_function_ = (NjCallback)pFunc;
}

/* 8C0575C2: the fog off (njFogMode with the fog's 0x800000 bits: its own code's mode 2) */
void njFogDisable(void)
{
    njFogMode(0x800000);
}

/* 8C0555DC: the fog mode: bits 22 and 23 of the parameter block's word 2 (the blend and filter word) */
void njFogMode(Uint32 mode)
{
    nj_param[2] = (nj_param[2] & 0xFF3FFFFF) | mode;
}

/* 8C03D7A0: the near and far clip planes, clamped to -1 .. -65535 (the Z values are negative); stored negated */
void njClipZ(Float n, Float f)
{
    if (n > -1.0f)
        n = -1.0f;
    if (n < -65535.0f)
        n = -65535.0f;
    if (f > -1.0f)
        f = -1.0f;
    if (f < -65535.0f)
        f = -65535.0f;
    _nj_clip_.n_clip = -n;
    _nj_clip_.f_clip = -f;
}

/* 8C055A34: the border colour (Kamui's) */
void njSetBorderColor(Uint32 color)
{
    kmSetBorderColor(color);
}

/* 8C05BD78: the screen goes blank (Kamui's) */
void njStopDisplay(void)
{
    kmBlankScreen(1);
}

/* 8C05BD96: the wait for vertical blank's count, then Kamui's */
void njSetWaitVsyncCount(Int count)
{
    _nj_waitvsync_count = count;
    kmSetWaitVsyncCount(count);
}

/* 8C055388: a context's defaults: eleven words (the PVR parameter block's eight, the rest) */
void njInitContext(Uint32 *c)
{
    c[0] = 0x808C0000;
    c[1] = 0xC8000000;
    c[2] = 0x949004C0;
    c[3] = 0;
    c[4] = 0x949004C0;
    c[5] = 0;
    c[6] = 0x80012;
    c[7] = 0xFFFFFFFF;
    c[8] = 0xFFFFFFFF;
    c[9] = 0x20000000;
    c[10] = 0;
}

/* 8C05B88C: the globals' defaults: the screen (500 units away, unit aspect) and the clip (far 60000, near 1), the
   six contexts, Kamui's culling register, and the two matrix stacks copied from the disc */
void njInitGlobal(void)
{
    const Uint32 *rom;
    Sint32 i, k;

    _nj_screen_.ax = 1.0f;
    _nj_screen_.ay = 1.0f;
    _nj_screen_.aspect = 1.0f;
    _nj_screen_.dist = 500.0f;
    _nj_screen_.xad = _nj_screen_.ax * _nj_screen_.dist;
    _nj_screen_.yad = -(_nj_screen_.ay * _nj_screen_.dist);
    _nj_screen_.ooxad = 1.0f / _nj_screen_.xad;
    _nj_screen_.ooyad = 1.0f / _nj_screen_.yad;
    _nj_clip_.f_clip = 60000.0f;
    _nj_clip_.n_clip = 1.0f;
    nj_flags = 0;
    nj_unk_a6a8 = 0;
    *(Uint32 *)&nj_tiny = 0x37800080;     /* 1.5259e-5 */
    for (i = 0; i < 6; i++)
        njInitContext(&nj_contexts[12 * i]);
    kmSetCullingRegister(0.01f);

    rom = (const Uint32 *)0x8C0D7874;
    for (k = 0; k < 48; k++)
        nj_mat_a[k] = rom[k];
    nj_mat_a[16] = 3;

    rom = (const Uint32 *)0x8C0D7934;
    for (k = 0; k < 48; k++)
        nj_mat_b[k] = rom[k];
    nj_mat_b[16] = 3;
}

/* 8C05B9BC: the screen's centre (half the width and height), and the clip's rectangle: (0, 0) to (w-1, h-1),
   relative to the centre */
void njInitGlobal2(void)
{
    Float w = _nj_screen_.w;
    Float h = _nj_screen_.h;
    Float cx, cy;

    _nj_screen_.cx = w / 2.0f;
    _nj_screen_.cy = h / 2.0f;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    _nj_clip_.d[0].x = 0.0f;
    _nj_clip_.d[0].y = 0.0f;
    _nj_clip_.d[1].x = w - 1.0f;
    _nj_clip_.d[1].y = h - 1.0f;
    _nj_clip_.x1 = (w - 1.0f) - cx;
    _nj_clip_.x0 = 0.0f - cx;
    _nj_clip_.y1 = (h - 1.0f) - cy;
    _nj_clip_.y0 = 0.0f - cy;
}


/* 8C05BC5E: the bytes a vertex buffer's passes need: each pass's five sizes (negative ones as 0), and Kamui's work
   area for the textures and small VQ areas; with the work area's size rounded up to 32 bytes */
Uint32 njCalcVertexBufferSize(NJS_VERTEXBUFFER_INFO *pVBInfo)
{
    Sint32 total = 0;
    Sint32 i, j;
    NjKmuArea a;

    for (i = 0; i < pVBInfo->nNumOfMaxPass; i++) {
        for (j = 0; j < 5; j++) {
            Sint32 v = pVBInfo->sPassInfo[i].nSize[j];

            if (v < 0)
                v = 0;
            total += v * 4;
        }
    }
    a.w[0] = 2;
    a.w[1] = 2;
    a.w[2] = pVBInfo->nNumOfTextures;
    a.w[3] = 0;
    a.w[4] = 0;
    a.w[5] = 0;
    a.w[6] = 0;
    a.w[7] = 0;
    a.w[8] = 0;
    a.w[9] = 0;
    a.w[10] = pVBInfo->nNumOfSmallVQ;
    kmuCalculateKamuiWorkareaSize(&a);
    return (total + a.w[13] + 0x1F) & 0xFFFFFFE0;
}

/* 8C05BA54: the vertex buffers: the Kamui configuration (its size, the flags, the texture memory, the buffers'
   addresses and the pass records: each size's negative mark and its share of the vertex space), the work area, and
   the frame's vertical blank and wait count, texture and context set up */
void njInitVertexBufferEx(NJS_VERTEXBUFFER_INFO *pVBInfo)
{
    Sint32 i, j;
    NjKmuArea a;
    Sint32 space;
    Uint32 end;
    Uint32 im;

    nj_km_config.size = 0x1F8;
    nj_km_config.flags = 0x100000;
    if (pVBInfo->bNoWaitVsync == 1)
        nj_km_config.flags = 0x100020;
    nj_blk_pp[0] = nj_blk_a;
    nj_blk_pp[1] = nj_blk_b;
    nj_km_config.pass_pp = nj_blk_pp;
    nj_km_config.buf_pp = &nj_buf;

    for (i = 0; i < pVBInfo->nNumOfMaxPass; i++) {
        nj_km_config.pass[i].first_neg = -1;
        for (j = 0; j < 5; j++) {
            Sint32 v = pVBInfo->sPassInfo[i].nSize[j];

            if (v < 0) {
                v = 0;
                nj_km_config.pass[i].first_neg = j;
                nj_km_config.flags |= 0x10;
            }
            nj_pass_sizes[i * 5 + j] = v << 2;
        }
        nj_km_config.pass[i].presort = (pVBInfo->sPassInfo[i].bPreSort != 0);
    }

    a.w[0] = 2;
    a.w[1] = 2;
    a.w[2] = pVBInfo->nNumOfTextures;
    a.w[3] = 0;
    a.w[4] = 0;
    a.w[5] = 0;
    a.w[6] = 0;
    a.w[7] = 0;
    a.w[8] = 0;
    a.w[9] = 0;
    a.w[10] = pVBInfo->nNumOfSmallVQ;
    kmuCalculateKamuiWorkareaSize(&a);
    nj_km_config.npass = pVBInfo->nNumOfMaxPass;
    nj_km_config.unk_0c = 2;
    nj_km_config.unk_28 = 2;
    nj_km_config.kmu_a = a.w[11];
    nj_km_config.kmu_b = a.w[12];
    nj_km_config.vbuf = pVBInfo->pVertexBuffer;
    nj_km_config.tex_mem = pVBInfo->nTextureMemorySize << 2;
    space = (Sint32)pVBInfo->nVertexBufferSize - (Sint32)((a.w[13] + 0x1F) & 0xFFFFFFE0);
    end = ((a.w[13] + 0x1F) & 0xFFFFFFE0) + (Uint32)pVBInfo->pVertexBuffer;
    nj_km_config.vbuf_end = end;
    nj_km_config.vbuf_free = space;
    nj_npasses = pVBInfo->nNumOfMaxPass;

    for (i = 0; i < pVBInfo->nNumOfMaxPass; i++) {
        for (j = 0; j < 5; j++) {
            Float fv = (Float)space;

            if (space < 0)
                fv = fv + 4294967296.0f;
            nj_km_config.pass[i].pct[j] = ((Float)(Sint32)nj_pass_sizes[i * 5 + j] / fv) * 100.0f;
        }
    }
    if (i >= pVBInfo->nNumOfMaxPass)
        nj_npasses = (Uint32)i;             /* the loop's end, as the game's last compare leaves the condition flag */

#ifdef __MWERKS__
    {
        register Uint32 sr = 0;

        asm {
            STC SR, sr
        };
        im = (sr >> 4) & 0x0F;
        sr = (sr & 0xFFFFFF0F) | (0x0F << 4);
        asm {
            LDC sr, SR
        };
    }
#else
    im = 0;
#endif
    kmyWaitVBlank(end);
    kmSetSystemConfiguration(&nj_km_config);
#ifdef __MWERKS__
    {
        register Uint32 sr = 0;

        asm {
            STC SR, sr
        };
        sr = (sr & 0xFFFFFF0F) | ((im & 0x0F) << 4);
        asm {
            LDC sr, SR
        };
    }
#endif
    njSetWaitVsyncCount(_nj_waitvsync_count);
    nj_tex_calc = njCalcTexture(0);
    njSetCurrentContext(0);
}

/* 8C055B34: the vertex buffer's address and the constant attributes and material (what the chunk models draw
   with); the second argument is not read by the game's routine */
void njInit3D(NJS_VERTEX_BUF *vbuf, Int vn)
{
    (void)vn;
    _nj_vertex_buf_ = vbuf;
    nj_flags = 0;
    _nj_constant_attr_and_ = 0xFFFFFFFF;
    _nj_constant_attr_or_ = 0;
    _nj_constant_material_.a = 255.0f;
    _nj_constant_material_.r = 0.0f;
    _nj_constant_material_.g = 0.0f;
    _nj_constant_material_.b = 0.0f;
}

/* 8C05D0B0: a texture size from the Kamui work area: which 0 is the first, 1 the second, 2 the one njInitVertexBufferEx
   stored (nj_tex_calc) */
Uint32 njCalcTexture(Uint32 which)
{
    Uint32 a, b;

    if (which == 2)
        return nj_tex_calc;
    FUN_8c030580(&a, &b);
    if (which == 0)
        return a;
    return b;
}

/* 8C05B50E: njInitSystem: the mode (its video kind's checks, the bits 4 to 6 and 16 to 19 and 30 and 31), the
   frame's width and height (and the screen's), the frame's bit depth and Kamui's display mode; the frame mode 0, 1
   or 3 is 16 bits, 4 is 24 and 5 is 32; the others keep the frame's own pointer. Then the palette extension, the
   callbacks cleared and set, and the globals' defaults. -1 for a mode the video kind refuses. */
Sint32 njInitSystem(Int mode_arg, Int frame, Int count)
{
    Uint32 mode = (Uint32)mode_arg;
    Uint32 m;
    Uint32 k;
    Uint32 *pm;

    if (nj_inited != 0) {
        njStopDisplay();
        kmResetRenderer();
    }
    _nj_waitvsync_count = count;

    if ((mode & 0x80000000) == 0) {
        k = nj_video_kind();
        if ((mode & 0x40000000) == 0) {
            if (k == 1) {
                if ((mode & 3) != 0)
                    return -1;
            } else if (k == 0) {
                if ((mode & 3) != 1)
                    return -1;
            } else if (k == 2) {
                if ((mode & 3) != 2)
                    return -1;
            }
        } else {
            if (k != 2)
                return -1;
        }
        m = mode;
    } else {
        k = nj_video_kind();
        m = mode & 0x7FFFFFFF;
        if (k == 1) {
            m = mode & 0x7FF1FFBF;
        } else if (k == 0) {
            m = (mode & 0x7FF1FFB3) | 1;
        } else if (k == 2) {
            m = m | 2;
        }
    }

    _nj_frame_mode_ = frame;
    _nj_display_mode_ = m;

    if ((m & 0x10) == 0) {
        _nj_screen_.w = 320.0f;
        _nj_frame_size_w = 0x140;
    } else {
        _nj_screen_.w = 640.0f;
        _nj_frame_size_w = 0x280;
    }

    if ((m & 0x40) != 0) {
        if ((m & 0x20) != 0) {
            _nj_screen_.h = 480.0f;
            switch (m & 0xE0000) {
            case 0x00000: _nj_frame_size_h = 0x1F0; break;
            case 0x20000: _nj_frame_size_h = 0x200; break;
            case 0x40000: _nj_frame_size_h = 0x210; break;
            case 0x60000: _nj_frame_size_h = 0x220; break;
            case 0x80000: _nj_frame_size_h = 0x230; break;
            }
        } else {
            _nj_screen_.h = 240.0f;
            switch (m & 0xE0000) {
            case 0x00000: _nj_frame_size_h = 0xF8; break;
            case 0x20000: _nj_frame_size_h = 0x100; break;
            case 0x40000: _nj_frame_size_h = 0x108; break;
            case 0x60000: _nj_frame_size_h = 0x110; break;
            case 0x80000: _nj_frame_size_h = 0x118; break;
            }
        }
    } else {
        if ((m & 0x20) != 0) {
            _nj_screen_.h = 480.0f;
            _nj_frame_size_h = 0x1E0;
        } else {
            _nj_screen_.h = 240.0f;
            _nj_frame_size_h = 0xF0;
        }
    }

    if ((m & 0x10000) != 0) {
        _nj_screen_.w = _nj_screen_.w * 2.0f;
        if ((m & 0x20) == 0)
            _nj_screen_.h = _nj_screen_.h * 2.0f;
    }

    pm = (Uint32 *)&_nj_frame_size_h;
    switch (frame) {
    case 0:
        pm = (Uint32 *)0;
        nj_frame_bpp = 0x10;
        break;
    case 1:
        pm = (Uint32 *)1;
        nj_frame_bpp = 0x10;
        break;
    case 3:
        pm = (Uint32 *)3;
        nj_frame_bpp = 0x10;
        break;
    case 4:
        pm = (Uint32 *)4;
        nj_frame_bpp = 0x18;
        break;
    case 5:
        pm = (Uint32 *)5;
        nj_frame_bpp = 0x20;
        break;
    }

    nj_dma_count = 0;
    kmSetDisplayMode(m & 0xFFF, pm, 1, (m & 0x10000) != 0);
    if ((m & 0x40) != 0) {
        nj_pal_ext_mode = ((m >> 16) & 0xE) >> 1;
        kmSetPALEXTCallback(njPalExtCallbackFunc, 0);
    }

    _nj_eor_function_ = 0;
    _nj_eov_function_ = 0;
    _nj_start_function_ = 0;
    _nj_render_function_ = 0;
    _nj_hsync_function_ = 0;
    kmSetEORCallback(njEORCallback, 0);
    kmSetEndOfVertexCallback(njEOVCallback, 0);
    kmSetHSyncCallback(njHSyncCallback, 0);
    kmSetHSyncLine(0);
    njInitGlobal2();
    nj_inited = 1;
    return 1;
}

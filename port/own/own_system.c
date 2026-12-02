/* own_system.c: the library started, and a frame begun and ended, the port's own (OWNLIB_PLAN.md), in place of
   match/src/nj_system.c and nj_frame.c: njInitSystem, njInitGlobal, njInit3D, njInitVertexBufferEx,
   njCalcVertexBufferSize, njClipZ, the fog's switch, the callbacks, njStartDraw and njRender.

   What the arcade's routines did for the PowerVR's vertex buffers and its DMA has nothing to do here: the port's own
   drawing hands the renderer its strips as it makes them (own_out.h), and host/kamui.c shows a frame when it is told
   the scene is over. What stays is what the game and the drawing read: the screen (its size, the perspective's
   distance, the centre), the clip, the draw state's defaults, the two light sets as they start.

   The variables themselves are the game's memory, where the arcade has them (the game's own code reads the screen's
   by address): they are declared here, not defined, and the port's build puts each name at its place
   (tools/gen_host.py's host_defs.ld). */
#include "sdk.h"
#include "nj_draw2d.h"

typedef void (*CALLBACK)(void);
extern NJS_SCREEN _nj_screen_;
extern NJS_CLIP _nj_clip_;
extern Int _nj_display_mode_, _nj_frame_mode_, _nj_waitvsync_count, _nj_frame_size_w, _nj_frame_size_h;
extern void *_nj_vertex_buf_;
extern Int _nj_calc_vertex_, _nj_calc_polygon_, _nj_draw_polygon_;
extern Uint32 _nj_constant_attr_and_, _nj_constant_attr_or_;
extern NJS_ARGB _nj_constant_material_;
extern CALLBACK _nj_eor_function_, _nj_eov_function_, _nj_start_function_, _nj_render_function_, _nj_hsync_function_;
extern Uint32 nj_contexts[72];              /* six draw states of twelve words; nj_param is the one in use */
extern Uint32 nj_mat_a[48], nj_mat_b[48];   /* the two light sets (own_light.c) */
extern Float nj_tiny;
extern Uint32 nj_inited, nj_in_frame, nj_pal_ext_mode, nj_tex_calc;
extern Sint32 nj_frame_bpp;

void njSetMotionCallback(void (*func)(NJS_CNK_OBJECT *obj));
/* host/kamui.c: the port's Kamui */
int kmResetRenderer(void), kmBlankScreen(Uint32 on), kmSetBorderColor(Uint32 argb), kmSetCullingRegister(Float f);
int kmSetDisplayMode(Uint32 mode, Uint32 bpp, Uint32 dither, Uint32 aa);
int kmSetPALEXTCallback(void (*f)(Uint32 *), void *arg);
int kmSetEORCallback(CALLBACK f, void *arg), kmSetEndOfVertexCallback(CALLBACK f, void *arg);
int kmSetHSyncCallback(CALLBACK f, void *arg), kmSetHSyncLine(Uint32 line), kmSetWaitVsyncCount(int n);
void kmyWaitVBlank(Uint32 arg);
int kmuCalculateKamuiWorkareaSize(Uint32 *w), kmSetSystemConfiguration(void *cfg);
int FUN_8c030580(Uint32 *total, Uint32 *maxblk);        /* the texture memory free, and its largest block */
int kmBeginScene(void *cfg), kmRender(Uint32 flip), kmEndScene(void *cfg);

/* ---- the draw state ---- */

void njSetCurrentContext(Int n)
{
    nj_param = nj_contexts + 12 * n;
}

/* a draw state as it starts: the PowerVR's control word, ISP word (a nearer pixel wins, tiny triangles culled) and
   TSP word (the source's alpha blended over, a bilinear filter, no fog), no texture, the colour mode, no texture
   list */
static void state_defaults(Uint32 *c)
{
    c[0] = 0x808C0000, c[1] = 0xC8000000, c[2] = 0x949004C0, c[3] = 0;
    c[4] = 0x949004C0, c[5] = 0, c[6] = 0x80012;
    c[7] = 0xFFFFFFFF, c[8] = 0xFFFFFFFF, c[9] = 0x20000000, c[10] = 0;
}

/* the fog's bits of the TSP word: 0 the table's fog, 0x800000 none */
void njFogMode(Uint32 mode)
{
    nj_param[2] = (nj_param[2] & 0xFF3FFFFF) | mode;
}

void njFogDisable(void) { njFogMode(0x800000); }

/* ---- the screen and the clip ---- */

/* the near and far depths (as the view's z: negative), kept within 1 and 65535 */
void njClipZ(Float n, Float f)
{
    n = n > -1.0f ? -1.0f : n < -65535.0f ? -65535.0f : n;
    f = f > -1.0f ? -1.0f : f < -65535.0f ? -65535.0f : f;
    _nj_clip_.n_clip = -n;
    _nj_clip_.f_clip = -f;
}

/* the library's variables as they start; the light sets as the game's image has them */
void njInitGlobal(void)
{
    const Uint32 *set_a = (const Uint32 *)0x8C0D7874, *set_b = (const Uint32 *)0x8C0D7934;
    const Uint32 tiny = 0x37800080;         /* 1.5259e-5: a weight's unit (1 / 65535, as the arcade has it) */
    Sint32 i;

    _nj_screen_.ax = _nj_screen_.ay = _nj_screen_.aspect = 1.0f;
    _nj_screen_.dist = 500.0f;
    _nj_screen_.xad = _nj_screen_.ax * _nj_screen_.dist;
    _nj_screen_.yad = -(_nj_screen_.ay * _nj_screen_.dist);
    _nj_screen_.ooxad = 1.0f / _nj_screen_.xad;
    _nj_screen_.ooyad = 1.0f / _nj_screen_.yad;
    _nj_clip_.f_clip = 60000.0f;
    _nj_clip_.n_clip = 1.0f;
    nj_flags = 0;
    njSetMotionCallback(0);
    *(Uint32 *)&nj_tiny = tiny;
    for (i = 0; i < 6; i++)
        state_defaults(nj_contexts + 12 * i);
    kmSetCullingRegister(0.01f);
    for (i = 0; i < 48; i++)
        nj_mat_a[i] = set_a[i], nj_mat_b[i] = set_b[i];
    nj_mat_a[16] = nj_mat_b[16] = 3;
}

/* the screen's centre, and the clip's window: the screen, from its centre */
static void centre_and_window(void)
{
    Float w = _nj_screen_.w, h = _nj_screen_.h, cx = w / 2.0f, cy = h / 2.0f;

    _nj_screen_.cx = cx, _nj_screen_.cy = cy;
    _nj_clip_.d[0].x = 0.0f, _nj_clip_.d[0].y = 0.0f;
    _nj_clip_.d[1].x = w - 1.0f, _nj_clip_.d[1].y = h - 1.0f;
    _nj_clip_.x1 = (w - 1.0f) - cx, _nj_clip_.x0 = 0.0f - cx;
    _nj_clip_.y1 = (h - 1.0f) - cy, _nj_clip_.y0 = 0.0f - cy;
}

void njInit3D(NJS_VERTEX_BUF *vbuf, Int vn)
{
    (void)vn;
    _nj_vertex_buf_ = vbuf;
    nj_flags = 0;
    _nj_constant_attr_and_ = 0xFFFFFFFF;
    _nj_constant_attr_or_ = 0;
    _nj_constant_material_.a = 255.0f;
    _nj_constant_material_.r = _nj_constant_material_.g = _nj_constant_material_.b = 0.0f;
}

/* ---- the callbacks ---- */

void njSetEORCallback(NJS_INT_FUNC pFunc) { _nj_eor_function_ = (CALLBACK)pFunc; }

static void end_of_render(void) { if (_nj_eor_function_ != 0) _nj_eor_function_(); }
static void end_of_vertex(void) { if (_nj_eov_function_ != 0) _nj_eov_function_(); }
static void hsync(void) { if (_nj_hsync_function_ != 0) _nj_hsync_function_(); }
static void pal_extension(Uint32 *p) { p[1] = nj_pal_ext_mode; }

void njSetBorderColor(Uint32 color) { kmSetBorderColor(color); }
void njStopDisplay(void) { kmBlankScreen(1); }

void njSetWaitVsyncCount(Int count)
{
    _nj_waitvsync_count = count;
    kmSetWaitVsyncCount(count);
}

/* ---- the start ---- */

/* which video the board is set for, from the game's image (0 NTSC, 1 VGA, 2 PAL; -1 when the image has none) */
static Sint32 video_kind(void)
{
    return *(const Uint32 *)0x8C0D8224 == 1 ? (Sint32)*(const Uint32 *)0x8C0D8230 : -1;
}

/* the display mode (NJD_RESOLUTION_...: bit 4 640 wide, bit 5 480 lines, bit 6 a PAL mode with its height in bits
   17-19, bit 16 the width doubled; its low two bits the video it is for) and the frame buffer's kind. A mode asked
   with bit 31 is fitted to the board's video, any other has to be for it: -1 if not. count: the vertical blanks a
   frame waits for */
Sint32 njInitSystem(Int mode_arg, Int frame, Int count)
{
    static const Sint32 pal_extra[5] = { 0x10, 0x20, 0x30, 0x40, 0x50 };
    Uint32 mode = (Uint32)mode_arg, m = mode;
    Sint32 kind = video_kind(), lines;

    if (nj_inited != 0) {
        njStopDisplay();
        kmResetRenderer();
    }
    _nj_waitvsync_count = count;
    if (mode & 0x80000000) {
        m = mode & 0x7FFFFFFF;
        if (kind == 1)
            m = mode & 0x7FF1FFBF;
        else if (kind == 0)
            m = (mode & 0x7FF1FFB3) | 1;
        else if (kind == 2)
            m = m | 2;
    } else if (mode & 0x40000000) {
        if (kind != 2)
            return -1;
    } else if ((kind == 1 && (mode & 3) != 0) || (kind == 0 && (mode & 3) != 1) || (kind == 2 && (mode & 3) != 2)) {
        return -1;
    }
    _nj_frame_mode_ = frame;
    _nj_display_mode_ = (Int)m;
    _nj_frame_size_w = m & 0x10 ? 640 : 320;
    lines = m & 0x20 ? 480 : 240;
    _nj_screen_.w = (Float)_nj_frame_size_w;
    _nj_screen_.h = (Float)lines;
    _nj_frame_size_h = lines;
    if ((m & 0x40) && (m >> 17 & 7) < 5)
        _nj_frame_size_h = lines + pal_extra[m >> 17 & 7] / (m & 0x20 ? 1 : 2);
    if (m & 0x10000) {
        _nj_screen_.w = _nj_screen_.w * 2.0f;
        if (!(m & 0x20))
            _nj_screen_.h = _nj_screen_.h * 2.0f;
    }
    nj_frame_bpp = frame == 4 ? 24 : frame == 5 ? 32 : 16;
    /* (the frame buffer's kind goes to Kamui as it comes for 0, 1, 3, 4 and 5; any other as the address of the
       height, as the arcade's does) */
    kmSetDisplayMode(m & 0xFFF, frame == 0 || frame == 1 || (frame >= 3 && frame <= 5) ? (Uint32)frame : (Uint32)&_nj_frame_size_h,
                     1, (m & 0x10000) != 0);
    if (m & 0x40) {
        nj_pal_ext_mode = (m >> 16 & 0xE) >> 1;
        kmSetPALEXTCallback(pal_extension, 0);
    }
    _nj_eor_function_ = _nj_eov_function_ = _nj_start_function_ = _nj_render_function_ = _nj_hsync_function_ = 0;
    kmSetEORCallback(end_of_render, 0);
    kmSetEndOfVertexCallback(end_of_vertex, 0);
    kmSetHSyncCallback(hsync, 0);
    kmSetHSyncLine(0);
    centre_and_window();
    nj_inited = 1;
    return 1;
}

/* ---- the vertex buffers the game sets aside ---- */

/* the bytes Kamui's own work area takes for a number of textures and small VQ textures */
static Uint32 work_area(const NJS_VERTEXBUFFER_INFO *info)
{
    Uint32 a[14] = { 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

    a[2] = (Uint32)info->nNumOfTextures;
    a[10] = (Uint32)info->nNumOfSmallVQ;
    kmuCalculateKamuiWorkareaSize(a);
    return (a[13] + 0x1F) & 0xFFFFFFE0;
}

/* what a vertex buffer for these passes has to hold: each pass's five lists (their sizes in words), and the work
   area */
Uint32 njCalcVertexBufferSize(NJS_VERTEXBUFFER_INFO *pVBInfo)
{
    Sint32 total = 0, i, j;
    Uint32 a[14] = { 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

    for (i = 0; i < pVBInfo->nNumOfMaxPass; i++)
        for (j = 0; j < 5; j++)
            if (pVBInfo->sPassInfo[i].nSize[j] > 0)
                total += pVBInfo->sPassInfo[i].nSize[j] * 4;
    a[2] = (Uint32)pVBInfo->nNumOfTextures;
    a[10] = (Uint32)pVBInfo->nNumOfSmallVQ;
    kmuCalculateKamuiWorkareaSize(a);
    return ((Uint32)total + a[13] + 0x1F) & 0xFFFFFFE0;
}

/* the buffers given. The port draws without them: Kamui is told the texture memory's size and whether a frame waits
   for the vertical blank, as its configuration carries them (host/kamui.c's KMCFG: the size, the flags, and at word 5
   the texture memory in bytes) */
void njInitVertexBufferEx(NJS_VERTEXBUFFER_INFO *pVBInfo)
{
    static Uint32 config[126];
    Uint32 largest;

    config[0] = sizeof config;
    config[1] = pVBInfo->bNoWaitVsync == 1 ? 0x100020 : 0x100000;
    config[5] = (Uint32)pVBInfo->nTextureMemorySize << 2;
    kmyWaitVBlank((Uint32)pVBInfo->pVertexBuffer + work_area(pVBInfo));
    kmSetSystemConfiguration(config);
    njSetWaitVsyncCount(_nj_waitvsync_count);
    FUN_8c030580(&nj_tex_calc, &largest);
    njSetCurrentContext(0);
}

/* the texture memory free (0), its largest free block (1), or what was free when the buffers were given (2) */
Uint32 njCalcTexture(Uint32 which)
{
    Uint32 total, largest;

    if (which == 2)
        return nj_tex_calc;
    FUN_8c030580(&total, &largest);
    return which == 0 ? total : largest;
}

/* ---- a frame ---- */

void njStartDraw(void)
{
    if (nj_in_frame == 0 && _nj_start_function_ != 0)
        _nj_start_function_();
    kmBeginScene(0);
    if (nj_in_frame == 0) {
        njSetCurrentContext(0);
        _nj_calc_vertex_ = _nj_calc_polygon_ = _nj_draw_polygon_ = 0;
        nj_in_frame = 1;
    }
}

/* the frame drawn and shown; Kamui's number for the render */
Sint32 njRender(void)
{
    Sint32 ret = kmRender(0);

    kmEndScene(0);
    nj_in_frame = 0;
    if (_nj_render_function_ != 0)
        _nj_render_function_();
    return ret;
}

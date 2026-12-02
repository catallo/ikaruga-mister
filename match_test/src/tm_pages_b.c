/* tm_pages_b.c: the test program's menu pages, part B (tm_pages_b.h): the page routines' dispatch and the text
   printing. */
#include "sdk.h"
#include <stdarg.h>
#include <stdio.h>
#include "tm_pages_b.h"

extern void FUN_8c048d90(void);
extern void FUN_8c04fa74(void);
extern Sint32 FUN_8c048adc(Uint32 n, void *buf);
extern Sint32 FUN_8c04f648(void);
extern void FUN_8c048d5e(void);
extern void *syMalloc(Uint32 size);

/* 8C04F034: calls FUN_8c048d90 (not named yet) and returns 0 */
Sint32 tm_call_then_zero(void)
{
    FUN_8c048d90();
    return 0;
}

/* 8C04F048: runs the page routine of the current page (tm_page_state.page), with the page state, and returns what
   it returns */
Sint32 tm_page_call(void)
{
    return DAT_8c05e518[tm_page_state.page](&tm_page_state);
}

/* 8C04F594: printf on the test menu's screen, at a column and a line of 16 dots: x is the line, y the column */
void tm_text_printf(Float x, Float y, const char *fmt, ...)
{
    NJS_POINT3 p;
    va_list ap;

    va_start(ap, fmt);
    vsprintf(tm_text_buf, fmt, ap);
    p.x = 640.0f - y * 16.0f;
    p.y = x * 16.0f;
    p.z = 1.0011f;
    tm_text_draw(0, tm_text_buf, &p, 0);
    va_end(ap);
}

/* 8C04F078: the test menu's fonts: four palette files read into one buffer and set as the palette banks, then the
   font texture named and loaded */
void tm_fonts_load(void)
{
    NJS_TEXPALETTE pl = tm_pal_init;
    NJS_TEXNAME tn;
    NJS_TEXLIST tl;
    void *buf;
    Sint32 i;

    buf = syMalloc(0x800);
    pl.palette = buf;
    njSetPaletteMode(2);
    for (i = 0; i < 4; i++) {
        nuLoadPaletteFile(tm_pal_names[i], &pl);
        njSetPaletteData(i << 8, pl.count, pl.palette);
    }
    syFree(buf);
    njSetTextureName(&tn, tm_file_names + 40, 0x80000000, 0x1000000);
    tl.textures = &tn;
    tl.nbTexture = 1;
    nuLoadTexture(&tl);
}

/* 8C04EEA0: the test menu starts: two blocks, the flags cleared, the fonts loaded, the backup checked (if it fails,
   two messages and the program stops), the page state set to the first page */
Sint32 tm_menu_init(void)
{
    Sint32 r;

    tm_menu_blocks[0] = syMalloc(52);
    syMemSet(tm_menu_blocks[0], 0, 52);
    tm_menu_blocks[1] = syMalloc(52);
    syMemSet(tm_menu_blocks[1], 0, 52);
    tm_flags_b[0] = tm_flags_b[1] = tm_flags_b[2] = tm_flags_b[3] = 0;
    tm_flags_a[0] = tm_flags_a[1] = tm_flags_a[2] = tm_flags_a[3] = 0;
    tm_fonts_load();
    FUN_8c04fa74();
    r = FUN_8c048adc(0x3c84, tm_probe_buf);
    if (r == -1) {
        njStartDraw();
        tm_text_printf(1.0f, 1.0f, tm_msgs + 0x269);
        tm_text_printf(1.0f, 2.0f, tm_msgs + 0x27b);
        njRender();
        for (;;) {
        }
    }
    if (r == 3) {
        FUN_8c04fa74();
    }
    if (FUN_8c04f648() < 0) {
        FUN_8c04fa74();
    }
    FUN_8c048d5e();
    tm_page_state.page = 0;
    tm_page_state.unk_02 = 4;
    return 0;
}

/* 8C04F294: draws a string of the 16-dot font from a position: one quad (four corners) a character, the pen moving
   along the line's direction by each character's width; the directions come from the routine flags & 2 selects,
   the scale of the line from bits 16 to 19 of flags */
typedef struct {                /* a corner: NJS_TEXTURE_VTX's layout */
    Float x, y, z;
    Float u, v;
    Uint32 col;                 /* 0xFFFFFFFF */
} TmTextVtx;

void tm_text_draw(Sint32 flags, const char *str, NJS_POINT3 *pos, Sint32 flag2)
{
    Float a[2];                 /* the direction of a character's width (the routine's first output) */
    Float b[2];                 /* the direction of the line's height (the second output) */
    TmTextVtx vtx[4];
    Float total;
    Float scale;
    Float s2;
    Float x0;
    Float y0;
    Float u;
    Float v;
    Float w;
    Float q0;
    Float q1;
    Uint32 n;
    Sint32 i;
    const char *p;
    Float *wp;

    ((void (*)(NJS_POINT3 *, Sint32, Float *, Float *))tm_draw_fns[flags & 2])(pos, flag2, a, b);
    total = 0.0f;
    for (i = 0; str[i] != 0; i++) {
        w = tm_font_widths[(Sint32)(Sint8)str[i] - 32];
        tm_line_widths[i] = w;
        total = total + w;
    }
    n = ((Uint32)flags >> 16) & 15;
    scale = total * tm_font_scales[n & 3];
    s2 = tm_font_scales[n >> 2];
    x0 = scale * a[0] + pos->x + s2 * b[0];
    y0 = scale * a[1] + pos->y + s2 * b[1];
    p = str;
    wp = tm_line_widths;
    njSetTextureNumG(0);
    njDrawTexture2DExStart(1);
    while (*p != 0) {
        Sint32 c = (Sint8)*p - 32;

        u = (Float)(c & 15) * 0.0625f;
        v = (Float)(Sint32)((Uint32)c >> 4) * 0.125f;
        w = *wp;
        q0 = a[0] * w;
        q1 = a[1] * w;
        vtx[0].x = x0;
        vtx[0].y = y0;
        vtx[0].z = pos->z;
        vtx[0].u = u;
        vtx[0].v = v;
        vtx[0].col = 0xFFFFFFFF;
        vtx[1].x = x0 + b[0];
        vtx[1].y = y0 + b[1];
        vtx[1].z = pos->z;
        vtx[1].u = u;
        vtx[1].v = v + 0.125f;
        vtx[1].col = 0xFFFFFFFF;
        vtx[2].x = x0 + q0;
        vtx[2].y = y0 + q1;
        vtx[2].z = pos->z;
        vtx[2].u = u + w * 0.0625f;
        vtx[2].v = v;
        vtx[2].col = 0xFFFFFFFF;
        vtx[3].x = x0 + q0 + b[0];
        vtx[3].y = y0 + q1 + b[1];
        vtx[3].z = pos->z;
        vtx[3].u = u + w * 0.0625f;
        vtx[3].v = v + 0.125f;
        vtx[3].col = 0xFFFFFFFF;
        njDrawTexture2DExSetData((NJS_TEXTURE_VTX *)vtx, 4);
        x0 = x0 + q0;
        y0 = y0 + q1;
        p = p + 1;
        wp = wp + 1;
    }
    njDrawTexture2DExEnd();
}

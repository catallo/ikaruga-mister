/* screen.c: the screen's set-up, the fade over the whole screen, the textures to load again */
#include "sdk.h"
#include <Njutil.h>
#include "task.h"
#include "screen.h"
#include "todo.h"

static char *pal_names[4] = { "pal_0.pvp", "pal_1.pvp", "pal_2.pvp", "pal_3.pvp" };

NJS_POLYGON_VTX fade_quad[4] = {
    { 0.0f, 0.0f, 1.0018f, 0 },
    { 0.0f, 480.0f, 1.0018f, 0 },
    { 640.0f, 0.0f, 1.0018f, 0 },
    { 640.0f, 480.0f, 1.0018f, 0 },
};

/* 8C07A2E4 */
void screen_init(void)
{
    NJS_TEXPALETTE pl = { 0 };
    void *buf;
    Uint32 i;

    fade_set(0, 0, 0, 0);
    fade_reset();
    buf = syMalloc(0x800);
    pl.palette = buf;
    njSetPaletteMode(2);
    for (i = 0; i < 4; i++) {
        nuLoadPaletteFile(pal_names[i], &pl);
        njSetPaletteData(i * 0x100, pl.count, pl.palette);
    }
    syFree(buf);
    FUN_8c07f640("SYSDAT", 0, DAT_8c0ddf00);
    njSetEORCallback(fog_eor);
    view_reset();
}

/* 8C07A3BC */
void view_reset(void)
{
    FUN_8c07ccd4();
    DAT_8c175414 = 0;
    njClipZ(-2.0f, -65536.0f);
    njFogDisable();
}

/* 8C07A3FC: the fade's colour, all four corners */
void fade_set(Uint8 a, Uint8 r, Uint8 g, Uint8 b)
{
    fade_quad[0].col = fade_quad[1].col = fade_quad[2].col = fade_quad[3].col = a << 24 | r << 16 | g << 8 | b;
}

/* 8C07A424 */
void fade_draw(void)
{
    if (fade_quad[0].col & 0xFF000000) {
        FUN_8c07afb0(DAT_8c175098);
        njDrawPolygon2DExStart(1);
        njDrawPolygon2DExSetData(fade_quad, 4);
        njDrawPolygon2DExEnd();
    }
}

/* 8C07A474: four colours into their a, r, g, b */
void color_split(Uint32 c0, Uint32 c1, Uint32 c2, Uint32 c3, Uint32 (*out)[4])
{
    out[0][0] = (c0 & 0xFF000000) >> 24;
    out[1][0] = (c1 & 0xFF000000) >> 24;
    out[2][0] = (c2 & 0xFF000000) >> 24;
    out[3][0] = (c3 & 0xFF000000) >> 24;
    out[0][1] = (c0 & 0x00FF0000) >> 16;
    out[1][1] = (c1 & 0x00FF0000) >> 16;
    out[2][1] = (c2 & 0x00FF0000) >> 16;
    out[3][1] = (c3 & 0x00FF0000) >> 16;
    out[0][2] = (c0 & 0x0000FF00) >> 8;
    out[1][2] = (c1 & 0x0000FF00) >> 8;
    out[2][2] = (c2 & 0x0000FF00) >> 8;
    out[3][2] = (c3 & 0x0000FF00) >> 8;
    out[0][3] = c0 & 0xFF;
    out[1][3] = c1 & 0xFF;
    out[2][3] = c2 & 0xFF;
    out[3][3] = c3 & 0xFF;
}

/* 8C07A504: the colour a part t of the way from one to another */
void color_lerp(Float t, Uint32 *from, Uint32 *to, Uint32 *out)
{
    Float s = 1.0f - t;

    *out = (Uint32)((Float)from[0] * s + (Float)to[0] * t) << 24 |
           (Uint32)((Float)from[1] * s + (Float)to[1] * t) << 16 |
           (Uint32)((Float)from[2] * s + (Float)to[2] * t) << 8 |
           (Uint32)((Float)from[3] * s + (Float)to[3] * t);
}

/* 8C07A610: the fade's task */
void fade_update(Fade *f)
{
    Uint32 i;

    switch (f->state) {
    case 0:
        if (fade_busy == 0) {
            fade_busy = 1;
            color_split(fade_quad[0].col, fade_quad[1].col, fade_quad[2].col, fade_quad[3].col, f->from);
            f->t = 0.0f;
            f->state++;
        }
        break;
    case 1:
        f->t += f->step;
        if (f->t < 1.0f) {
            for (i = 0; i < 4; i++)
                color_lerp(f->t, f->from[i], f->to[i], &fade_quad[i].col);
        } else {
            for (i = 0; i < 4; i++)
                fade_quad[i].col = f->to[i][0] << 24 | f->to[i][1] << 16 | f->to[i][2] << 8 | f->to[i][3];
            fade_busy = 0;
            task_end(f);
        }
        break;
    }
}

/* 8C07A788: fades the screen to four corner colours over a number of frames; the task's work, or 0 */
Fade *fade_start(Uint32 c0, Uint32 c1, Uint32 c2, Uint32 c3, Uint32 frames)
{
    Fade *f;

    if (fade_lock != 0) return 0;
    f = task_create((void (*)(void *))fade_update, 0, sizeof(Fade), 0);
    if (f != 0) {
        f->state = 0;
        color_split(c0, c1, c2, c3, f->to);
        f->step = 1.0f / (Float)frames;
    }
    return f;
}

/* 8C07A81C */
void fade_stop(void)
{
    if (fade_lock == 0) {
        task_list_end_update(0, (void (*)(void *))fade_update);
        fade_busy = 0;
    }
}

/* 8C07A84C */
void fade_reset(void)
{
    fade_busy = 0;
    fade_lock = 0;
}

/* 8C07A860: loads again the textures that were put down for it */
void tex_reload_flush(void)
{
    while (tex_reload_count != 0) {
        tex_reload_count--;
        njReLoadTextureLodNumG(tex_reload[tex_reload_count].index, tex_reload[tex_reload_count].texture,
                               tex_reload[tex_reload_count].lod);
    }
}

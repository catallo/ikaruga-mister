/* ring_fx.c: two rings of waves at a place (wave_create), one that thins inward and one that spreads, and the
   draw of a 0x7C-byte task (list 4, update 8C08E998) that draws two sprites at a point of its matrix */
#include "sdk.h"
#include "sprite.h"
#include "ring_fx.h"

extern void hud_point_place(NJS_POINT3 *p);            /* 8C090014 */

/* 8C08E6C4: a wave (63 segments) at pos: its inner radius starts at size and goes down by size / 24 a frame, its
   outer is size; its alpha steps up by 10 */
void wave_ring_in(Float *pos, Float size)
{
    Float scale[2];
    Float factor[2];
    struct {
        WaveSpec spec;
        Sint32 rot[3];
    } l;

    factor[0] = 1.05f;
    factor[1] = 1.05f;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    l.rot[0] = 0;
    l.rot[1] = 0;
    l.rot[2] = 0;
    l.spec.pos = pos;
    l.spec.rot = l.rot;
    l.spec.scale = scale;
    l.spec.factor = factor;
    *(Float *)&l.spec.r1 = size;
    *(Float *)&l.spec.dr1 = -size / 24.0f;
    *(Float *)&l.spec.r2 = size;
    *(Float *)&l.spec.dr2 = 0.0f;
    *(Float *)&l.spec.v = 1.0f;
    *(Float *)&l.spec.dv = 0.0f;
    l.spec.sprite = 0x018E0000;
    l.spec.flags = 3;
    l.spec.step = 10;
    l.spec.alpha = 0;
    l.spec.duration = 0;
    wave_create(&l.spec, 0x3F);
}

/* 8C08E780: a wave (63 segments) at pos: its inner radius starts at 0 and its outer at size, both growing by
   size * 4 / 75 a frame; its alpha steps down by 17 from 255 after 60 frames */
void wave_ring_out(Float *pos, Float size)
{
    Float scale[2];
    Float factor[2];
    struct {
        WaveSpec spec;
        Sint32 rot[3];
    } l;

    factor[0] = 1.0f;
    factor[1] = 1.0f;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    l.rot[0] = 0;
    l.rot[1] = 0;
    l.rot[2] = 0;
    l.spec.pos = pos;
    l.spec.rot = l.rot;
    l.spec.scale = scale;
    l.spec.factor = factor;
    *(Float *)&l.spec.r1 = 0.0f;
    *(Float *)&l.spec.dr1 = size * 4.0f / 75.0f;
    *(Float *)&l.spec.r2 = size;
    *(Float *)&l.spec.dr2 = size * 4.0f / 75.0f;
    *(Float *)&l.spec.v = 1.0f;
    *(Float *)&l.spec.dv = 0.0f;
    l.spec.sprite = 0x018E0000;
    l.spec.flags = 0;
    l.spec.step = -17;
    l.spec.alpha = 0xFF;
    l.spec.duration = 60;
    wave_create(&l.spec, 0x3F);
}

/* 8C08E840: the draw: in its matrix, its point put through it; phases 0 and 1: two sprites (0x10A02) with their
   alphas and scales; later one big (0x10A00) and one of scale 12 */
void ring_task_draw(void *work)
{
    RingTask *w = work;
    NJS_POINT2 sc;

    njPushMatrixEx();
    njSetMatrix(0, &w->matrix);
    hud_point_place(&w->point);
    if (w->phase < 2) {
        ((Uint8 *)&draw_color_a)[3] = w->alpha_a;
        sc.x = w->scale_a;
        sc.y = sc.x;
        sprite_draw_here_z(1.0004f, 0x218E0000, 0x10A02, &sc, 0);
        ((Uint8 *)&draw_color_a)[3] = w->alpha_b;
        sc.x = w->scale_b;
        sc.y = sc.x;
        sprite_draw_here_z(1.0005f, 0x21840000, 0x10A02, &sc, 0);
    } else {
        ((Uint8 *)&draw_color_a)[3] = w->alpha_c;
        sc.x = w->scale_c;
        sc.y = sc.x;
        sprite_draw_here_z(1.0005f, 0x218F0000, 0x10A00, &sc, 0);
        ((Uint8 *)&draw_color_a)[3] = w->alpha_c;
        sc.x = 12.0f;
        sc.y = 12.0f;
        sprite_draw_here_z(1.0004f, 0x218B0000, 0x10A00, &sc, 0);
    }
    njPopMatrixEx();
}

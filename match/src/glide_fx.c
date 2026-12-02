/* glide_fx.c: a sprite that glides from its start to the screen's place (glide_update), its sprite drawn at it
   (glide_draw). Its alpha rises, and at the end falls while the holder's alpha rises. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "sprite2d.h"
#include "glide_fx.h"

/* 8C08D188: a glide (task glide_update, draw glide_draw, list 5, work 0x48); holder_alpha is the byte it raises
   at the end; values: the start x, y, the start's z (values[0], [1], [3]) and values[4] */
void glide_create(Uint8 *holder_alpha, Float *values)
{
    Glide *g;

    g = task_create(glide_update, glide_draw, 0x48, 5);
    if (g != 0) {
        g->holder_alpha = holder_alpha;
        g->counter = 0;
        g->alpha = 0;
        g->start_x = values[0];
        g->start_y = values[1];
        g->start_y2 = values[1];
        g->start_s = values[3];
        g->unk_2C = values[4];
        g->end_x = 320.0f;
        g->end_y = 240.0f;
        g->end_depth = 1.0017f;
        g->unk_3C = 1.0f;
        g->end_s = 1.0f;
    }
}

/* 8C08D09C: the glide's update: its counter up 0x200; alpha up 10 to 0x78 until the counter is 0x4000, then down
   10 (ends at 0) while the holder's alpha rises 3 (to 0xFF); its place and scale follow the sine of the counter
   from the start to the end */
void glide_update(void *work)
{
    Glide *g = work;
    Float s;
    Float rest;

    g->counter += 0x200;
    if (g->counter < 0x4000) {
        if (g->alpha < 0x78) {
            g->alpha += 10;
        }
    } else {
        if (g->alpha == 0) {
            task_end(g);
            return;
        }
        g->alpha -= 10;
        if (*g->holder_alpha < 0xFC) {
            *g->holder_alpha += 3;
        } else {
            *g->holder_alpha = 0xFF;
        }
    }
    s = njSin(g->counter);
    rest = 1.0f - s;
    g->x = s * g->end_x + g->start_x * rest;
    g->y = s * g->end_y + g->start_y * rest;
    g->depth = g->end_depth;
    g->sx = s * g->end_s + g->start_s * rest;
    g->sy = s * g->end_s + g->start_s * rest;
}

/* 8C08D06C: the glide's draw: its alpha is draw_color_a's, and its sprite (0x11901, blend 0x25000002) at its place */
void glide_draw(void *work)
{
    Glide *g = work;

    ((Uint8 *)&draw_color_a)[3] = g->alpha;
    sprite_draw_pos(0x25000002, 0x11901, (SpritePos *)&g->x, 0);
}

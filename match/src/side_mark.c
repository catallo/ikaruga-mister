/* side_mark.c: a side's colour mark on the screen (side_mark.h): made at a stage's start for the side that plays (the
   backup's colour, or the mode select's choice when the backup says 3), drawn from its sprites of the colour (bank 5,
   set 9) for 240 frames, the sprites shown in 12 frames of every 16. */
#include "sdk.h"
#include "task.h"
#include "sprite2d.h"
#include "game.h"
#include "side_mark.h"

extern Uint8 DAT_8c1e4057;              /* 8C1E4057: the backup's byte 0x13: 3 when the colour comes from DAT_8c174e14 */
extern Uint8 DAT_8c174e14;              /* 8C174E14: the mode select's choice (0 or 2 for the two colours) */

/* 8C0D4388: a side's mark: its task (list 5, work 0x10, no update, draw 8C0D42AC), its colour, the timer 240, its place
   on the screen (x 296 for colour 0 and 280 otherwise, y 240, z 1.0017) */
void side_mark_make(Uint8 colour)
{
    SideMark *w;

    w = task_create(0, side_mark_draw, 0x10, 5);
    if (w != 0) {
        w->colour = colour;
        w->timer = 240;
        if (colour == 0) {
            w->x = 296.0f;
        } else {
            w->x = 280.0f;
        }
        w->y = 240.0f;
        w->z = 1.0017f;
    }
}

/* 8C0D42AC: the mark's draw: its timer goes down; at 0 the task ends. Otherwise, in 12 frames of every 16 (g_frame
   and 15 below 12), its sprites: two of bank 5 set 9 for colour 0 (0x50900, 0x50901), three for the other
   (0x50902 to 0x50904), at its place, no flags, no angle */
void side_mark_draw(void *work)
{
    SideMark *w;

    w = work;
    w->timer--;
    if (w->timer == 0) {
        task_end(w);
    } else if ((g_frame & 15) < 12) {
        if (w->colour == 0) {
            sprite_draw_pos(0x5000000, 0x50900, (SpritePos *)&w->x, 0);
            sprite_draw_pos(0x5000000, 0x50901, (SpritePos *)&w->x, 0);
        } else {
            sprite_draw_pos(0x5000000, 0x50902, (SpritePos *)&w->x, 0);
            sprite_draw_pos(0x5000000, 0x50903, (SpritePos *)&w->x, 0);
            sprite_draw_pos(0x5000000, 0x50904, (SpritePos *)&w->x, 0);
        }
    }
}

/* 8C0D4400: the stage's start, in a game (not the attract): the colour is the backup's byte 0x13, or DAT_8c174e14 when
   that is 3; colour 0 makes the mark of side 0, colour 2 the mark of side 1, others make none */
void side_mark_start(void)
{
    Uint8 colour;

    if (g_attract_q == 0) {
        colour = DAT_8c1e4057;
        if (colour == 3) {
            colour = DAT_8c174e14;
        }
        if (colour == 0) {
            side_mark_make(0);
        } else if (colour == 2) {
            side_mark_make(1);
        }
    }
}

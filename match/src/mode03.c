/* mode03.c: scene 3, a short scene (at run time it went back to mode 2, the title, within 5 seconds): its task (mode03.h),
   the start (mode03_handler), the update (the fades and the wait, then the title) and the draw (a sprite at the screen's
   side position once bank 2 is loaded). */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "loader.h"
#include "screen.h"
#include "text.h"
#include "sprite2d.h"
#include "mode03.h"

extern char DAT_8c114c34[];             /* 8C114C34: the scene's bank file's name (mode03_handler) */
extern LoadEntry PTR_8c114c3c[];        /* 8C114C3C: the scene's bank table */

/* 8C0D0548: the scene's update: state 0 waits until bank 2 is loaded, then fades in (90 frames from black); 1 waits
   more than 300 frames, then fades to black (90 frames); 2 waits 90 frames; 3 sets g_mode 2 (the title) */
void mode03_update(void *work)
{
    Mode03 *w = work;

    if (w->state == 0) {
        w->loaded = bank_state(2) == 0;
        if (w->loaded != 0) {
            fade_start(0, 0, 0, 0, 90);
            w->state++;
        }
    } else if (w->state == 1) {
        w->timer++;
        if (w->timer > 300) {
            fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
            w->timer = 0;
            w->state++;
        }
    } else if (w->state == 2) {
        if (w->timer++ == 90) {
            w->state++;
        }
    } else if (w->state == 3) {
        g_mode = 2;
    }
}

/* 8C0D0504: the scene's draw, once bank 2 is loaded: a sprite (bank 2, set 0, sprite 0) at the side position of the
   player's view's middle */
void mode03_draw(void *work)
{
    Mode03 *w = work;
    SpritePos p;

    if (w->loaded != 0) {
        side_pos(1, (NJS_POINT2 *)&p, 0.0f, 0.0f);
        p.z = 1.0017f;
        sprite_draw_pos(0, 0x20000, &p, 0);
    }
}

/* 8C0D0600: mode 3's start: its task (mode03_update, mode03_draw, work 4, list 0) with the state 0, bank 2 loaded in the
   background from the scene's table, and the screen made black */
Sint32 mode03_handler(void)
{
    Mode03 *w;

    w = task_create(mode03_update, mode03_draw, 4, 0);
    if (w != 0) {
        w->timer = 0;
        w->state = 0;
        w->loaded = 0;
    }
    bank_load_bg(DAT_8c114c34, 2, PTR_8c114c3c);
    fade_set(0xFF, 0, 0, 0);
    return 0;
}

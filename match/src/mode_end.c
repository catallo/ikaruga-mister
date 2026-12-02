/* mode_end.c: the ending (scene 12): its bank (ENDING, bank 2), its logo's sprite, its update task (the wait, the
   press that leaves it, the fade, and the end: the backup's records and the next scene), and the end the mode's own
   task makes (the records, the next scene). The bank's load (8C0D1C74) is left out: its string shares a pool with
   the credits' text (TREASURE, ENDING), which is not written yet. */
#include "sdk.h"
#include "task.h"
#include "loader.h"
#include "sprite.h"
#include "sprite2d.h"
#include "screen.h"
#include "backup.h"
#include "game.h"
#include "mode_end.h"

extern Uint8 DAT_8c174e20;              /* 1: the game was started from the practice */
extern Uint8 DAT_8c175984;
extern Uint8 DAT_8c1e7cc8;
extern Uint8 DAT_8c1e7d3c;
extern void FUN_8c080a20(void);         /* 8C080A20: the scene's end (not named here) */
extern void FUN_8c08531c(void);         /* 8C08531C (not named here) */

SpritePos ending_logo_pos = { 320.0f, 240.0f, 1.0017f, 0.0f, 0.0f };    /* 8C115084: the logo's place */

/* 8C0D1760: the logo's sprite (0x20200, flags 0x4000000) at its place; a task's draw takes no work */
void ending_logo_draw(void)
{
    sprite_draw_pos(0x4000000, 0x20200, &ending_logo_pos, 0);
}

/* 8C0D1784: the ending's update task (work: the timer at +0, the phase byte at +2). Phase 0 starts (timer 0x834) once
   no fade runs; phase 1 waits: a press on a pad (in play, bits 0x3070F) or the timer's end fades the screen out
   (0xFF000000, 90 frames) and moves on to phase 2; phase 2 waits for the fade and makes the records, then the next
   scene: 2 (the title) when the game came from the practice, else 4 (the ending's end) */
void ending_update(EndingWork *w)
{
    if (w->phase == 2) {
        if (fade_busy != 0) {
            return;
        }
        backup_add_game(0);
        backup_add_game(1);
        backup_add_time();
        if (DAT_8c174e20 != 0) {
            g_mode = 2;
            return;
        }
        DAT_8c175984 = 1;
        FUN_8c080a20();
        if (DAT_8c1e7d3c != 0) {
            FUN_8c08531c();
        }
        DAT_8c174e0c = 1;
        g_mode = 4;
        DAT_8c1e7cc8 = 1;
        return;
    }
    if (w->phase == 0) {
        if (fade_busy == 0) {
            w->phase = 1;
            w->timer = 0x834;
        }
    }
    if (w->phase != 1) {
        return;
    }
    if (((DAT_8c174e4c & 1) == 0 || (pad1_q[0]->pressed & 0x3070F) == 0) &&
        ((DAT_8c174e4c & 2) == 0 || (pad1_q[1]->pressed & 0x3070F) == 0)) {
        w->timer = w->timer - 1;
        if (w->timer != 0) {
            return;
        }
    }
    w->phase = w->phase + 1;
    fade_set(0, 0, 0, 0);
    fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
}

/* 8C0D1A5C: the ending's end: the records (player 0 and 1's game lengths, the time), then the next scene: 4 (the
   ending's end, with the sound muted and the stage's flags) when the game did not come from the practice, else 2 */
void ending_end(void)
{
    backup_add_game(0);
    backup_add_game(1);
    backup_add_time();
    if (DAT_8c174e20 == 0) {
        DAT_8c175984 = 1;
        FUN_8c080a20();
        DAT_8c1e7cc8 = 1;
        DAT_8c174e0c = 1;
        g_mode = 4;
    } else {
        g_mode = 2;
    }
}

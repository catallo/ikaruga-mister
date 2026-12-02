/* credits.c: the ending's credits, in scene 12 (mode12_handler, 8C0D1C94): the bank ENDING (8C0D1C74), the credits'
   task (credits_update, 8C0D1AC4: the scroll and its fades; credits_draw, 8C0D190C: the rows on the screen) and their table
   (credits_rows, 8C114DA0). The ending's own task (mode_end.c) runs when the flag DAT_8c174e40 is set. */
#include "sdk.h"
#include "task.h"
#include "loader.h"
#include "sprite2d.h"
#include "text.h"
#include "screen.h"
#include "sound.h"
#include "score.h"
#include "rank_task.h"
#include "script.h"
void stage_cam_create_q(Sint32 parent);   /* 8C08A138 (camera.h is not included: its declarations clash) */
#include "game.h"
#include "credits.h"

extern LoadEntry PTR_8c115594[];        /* 8C115594: the ENDING bank's table (its own file's) */
extern Uint8 DAT_8c174e40;              /* 0: the credits; else the ending's own task (mode_end.c) */
extern Uint8 play_mode;                 /* 8C174E4C: the players in play (bits 0 and 1) */
extern Uint32 draw_color_a;             /* 8C0DD998: the colour of the sprites drawn with bit 29: its low byte is the alpha */
extern void ending_update(void *work);  /* 8C0D1784 (mode_end.c) */
extern void ending_logo_draw(void);     /* 8C0D1760 (mode_end.c) */
extern void ending_end(void);           /* 8C0D1A5C (mode_end.c) */
extern void FUN_8c0d1f20(void);         /* 8C0D1F20 (not named here) */
void sprite_text_draw(Uint32 flags, Float *pos, char *text);   /* 8C0D1678 */

/* the table of the credits' rows (the work's row walks it): the rows that are text (mode 0, the 16-dot font; flags bit 1
   the sprite font) or a sprite (mode 1: arg is its id); the last row has x -1 */
CreditRow credits_rows[37] = {
    { 8.0f, 80.0f, 0x25000000, 1, (void *)0x20100 },
    { -200.0f, 240.0f, 0x24000000, 0, "Director" },
    { -200.0f, 16.0f, 0x24000002, 0, "HIROSHI IUCHI" },
    { -200.0f, 64.0f, 0x24000000, 0, "Co-Director" },
    { -200.0f, 16.0f, 0x24000002, 0, "ATSUTOMO NAKAGAWA" },
    { -200.0f, 128.0f, 0x24000000, 0, "Main program" },
    { -200.0f, 16.0f, 0x24000002, 0, "ATSUTOMO NAKAGAWA" },
    { -200.0f, 128.0f, 0x24000000, 0, "Character/Object design" },
    { -200.0f, 16.0f, 0x24000002, 0, "E[SUZUKI" },
    { -200.0f, 64.0f, 0x24000000, 0, "BG graphic design" },
    { -200.0f, 16.0f, 0x24000002, 0, "HIROSHI IUCHI 13" },
    { -200.0f, 128.0f, 0x24000000, 0, "Music by" },
    { -200.0f, 16.0f, 0x24000002, 0, "HIROSHI IUCHI" },
    { -200.0f, 64.0f, 0x24000000, 0, "Sound effect/GM data edit" },
    { -200.0f, 16.0f, 0x24000002, 0, "SATOSHI MURATA" },
    { -200.0f, 128.0f, 0x24000000, 0, "G.rev staff" },
    { -200.0f, 32.0f, 0x24000000, 0, "Management" },
    { -200.0f, 16.0f, 0x24000002, 0, "HIROYUKI MARUYAMA" },
    { -200.0f, 64.0f, 0x24000000, 0, "Sub program" },
    { -200.0f, 16.0f, 0x24000002, 0, "KATSUYUKI FUJITA" },
    { -200.0f, 64.0f, 0x24000000, 0, "BG graphic design" },
    { -200.0f, 16.0f, 0x24000002, 0, "HIDEYUKI KATOH" },
    { -200.0f, 128.0f, 0x24000000, 0, "Art works" },
    { -200.0f, 16.0f, 0x24000002, 0, "YASUSHI SUZUKI" },
    { -200.0f, 64.0f, 0x24000000, 0, "PC edition prototype/" },
    { -200.0f, 16.0f, 0x24000000, 0, "Tutorial game program" },
    { -200.0f, 16.0f, 0x24000002, 0, "SHIROTG" },
    { -200.0f, 64.0f, 0x24000000, 0, "Receptionist" },
    { -200.0f, 16.0f, 0x24000002, 0, "HARUKO HOSAKA" },
    { -200.0f, 64.0f, 0x24000000, 0, "Special thanks (SEGA)" },
    { -200.0f, 16.0f, 0x24000002, 0, "KAORU UNO" },
    { -200.0f, 32.0f, 0x24000002, 0, "TOSHIAKI YUASA" },
    { -200.0f, 128.0f, 0x24000000, 0, "Executive producer" },
    { -200.0f, 16.0f, 0x24000002, 0, "MASATO MAEGAWA" },
    { -200.0f, 160.0f, 0x24000000, 0, "Presented by" },
    { -200.0f, 16.0f, 0x24000002, 0, "TREASURE" },
    { -1.0f, 0.0f, 0, 0, NULL }
};

/* the scratch place the rows' positions are made in: the game uses the logo's scale words (8C115090, 8C115094) */
#define CREDIT_AT ((Float *)0x8C115090)


/* 8C0D190C: the credits' draw (a task's draw): the rows from the work's row down the screen, from its y, while the row's
   x is not -1 (the table's end). Each row's alpha (the low byte of draw_color_a): (240 - y) * 255 / 16 for y from -240 to
   240 (at most 255), and for y below -240, 255 - (-240 - y) * 255 / 16; rows at 240 and up are not drawn. A row of mode
   0 is text: flags bit 1 clear, side_pos and text_draw; set, the sprite font (sprite_text_draw, the flag cleared). A row
   of mode 1 is a sprite (sprite_draw_pos) at its x + 80 + 240 and y - 80 + 320. Each row's y is the one before plus the
   next row's gap. */
void credits_draw(void *work)
{
    CreditWork *w = work;
    CreditRow *row = w->row;
    Float y = w->y;
    Float a;

    while (row->x != -1.0f) {
        if (y < 240.0f) {
            if (y >= -240.0f) {
                a = (240.0f - y) * 255.0f / 16.0f;
                if (a > 255.0f) {
                    a = 255.0f;
                }
            } else {
                a = 255.0f - (-240.0f - y) * 255.0f / 16.0f;
            }
            ((Uint8 *)&draw_color_a)[3] = (Uint8)(Sint32)a;
            if (row->mode == 0) {
                if ((row->flags & 2) == 0) {
                    side_pos(1, (NJS_POINT2 *)CREDIT_AT, (Float)(Sint32)row->x, (Float)(Sint32)y);
                    text_draw(row->flags, row->arg, (SpritePos *)CREDIT_AT, 0);
                } else {
                    CREDIT_AT[0] = (Float)(Sint32)row->x;
                    CREDIT_AT[1] = (Float)(Sint32)y;
                    sprite_text_draw(row->flags & ~2, CREDIT_AT, row->arg);
                }
            } else if (row->mode == 1) {
                CREDIT_AT[0] = (Float)(Sint32)row->x + 80.0f + 240.0f;
                CREDIT_AT[1] = ((Float)(Sint32)y - 80.0f) + 320.0f;
                sprite_draw_pos(row->flags, (Uint32)row->arg, (SpritePos *)CREDIT_AT, 0);
            }
        }
        row = row + 1;
        y = y + row->gap;
    }
}

/* 8C0D1AC4: the credits' update (a task's update, work 0xC: phase, the row, y). Phase 0 starts when no fade runs: the
   row is the table's first, y 320. Phase 1 scrolls: y up by 0.5 a frame; while y is below -256 the row moves on (and y
   takes its gap); the table's end starts the fade out (90 frames) and phase 2. A press of a player in play (bits 0x3070F
   of pad +0x10; not while stage_state_q flags[2]) starts that fade and phase 3, which scrolls on while its fade runs.
   Phases 2 and 3 end when the fade is over: ending_end. */
void credits_update(void *work)
{
    CreditWork *w = work;

    if (w->phase == 0) {
        if (fade_busy == 0) {
            w->row = credits_rows;
            w->y = 320.0f;
            w->phase = 1;
        }
        return;
    }
    if (w->phase == 2) {
        if (fade_busy == 0) {
            ending_end();
        }
        return;
    }
    if (w->phase == 3) {
        if (fade_busy == 0) {
            ending_end();
            return;
        }
    } else if (w->phase != 1) {
        return;
    }
    w->y = w->y + -0.5f;
    if (w->y < -256.0f) {
        w->row = w->row + 1;
        if (w->row->x == -1.0f && w->phase == 1) {
            snd_midi_vol(0, -127, 0x4000);
            fade_set(0, 0, 0, 0);
            fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
            w->phase = 2;
        }
        w->y = w->y + w->row->gap;
    }
    if (w->phase != 1) {
        return;
    }
    if (stage_state_q.flags[2] != 0) {
        return;
    }
    if (((play_mode & 1) != 0 && (pad1_q[0]->pressed & 0x3070F) != 0) ||
        ((play_mode & 2) != 0 && (pad1_q[1]->pressed & 0x3070F) != 0)) {
        snd_midi_vol(0, -127, 0x4000);
        fade_set(0, 0, 0, 0);
        fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
        w->phase = 3;
    }
}

/* 8C0D1C74: the bank ENDING (bank 2) by name, from the bank table at 8C115594, async as given (a tail call) */
Sint32 ending_bank_load(Sint32 async)
{
    return bank_load_ex(async, "ENDING", 2, PTR_8c115594);
}

/* 8C0D1C94: mode 12, the ending's scene: the bank; the camera; FUN_8c0d1f20; unless the stage's no-joining flag
   (unk_17) is set, the ranking of each player in play whose score makes a board (rank_check, rank_start). Then the
   ENDING's own task (DAT_8c174e40 set: ending_update, ending_logo_draw, 4 bytes, phase 0 at +2) or the credits' task
   (credits_update, credits_draw, 0xC bytes, phase 0), each with its fade. Returns 0 */
Sint32 mode12_handler(void)
{
    void *t;

    ending_bank_load(0);
    stage_cam_create_q(0);
    FUN_8c0d1f20();
    if (stage_state_q.unk_17 == 0) {
        if ((play_mode & 1) != 0 && rank_check(0) != 0) {
            rank_start(0);
        }
        if ((play_mode & 2) != 0 && rank_check(1) != 0) {
            rank_start(1);
        }
    }
    if (DAT_8c174e40 == 0) {
        t = task_create((void (*)(void *))credits_update, (void (*)(void *))credits_draw, 0xC, 0);
        if (t != NULL) {
            *(Sint32 *)t = 0;
        }
        fade_set(0xFF, 0xFF, 0xFF, 0xFF);
        fade_start(0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 120);
    } else {
        t = task_create((void (*)(void *))ending_update, (void (*)(void *))ending_logo_draw, 4, 0);
        if (t != NULL) {
            ((Uint8 *)t)[2] = 0;
        }
        fade_set(0xFF, 0, 0, 0);
        fade_start(0, 0, 0, 0, 120);
    }
    return 0;
}

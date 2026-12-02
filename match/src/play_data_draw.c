/* play_data_draw.c: the draw of the ranking's timeout task (rank_timeout.c): the play-data page shown after a game: the
   title with the players, the settings (difficulty, extend, player stock), a blinking "You're Real DOT-EATER(S)!" when
   every chapter's chain is full, the total score, then each chapter's score and its longest chain. */
#include "sdk.h"
#include "game.h"
#include "sprite2d.h"
#include "text.h"
#include "title.h"
#include "play_data_draw.h"

#define sprintf sscanf                  /* the C library's sprintf (8C074D0C): see attract.c */

extern Uint8 DAT_8c174e18;              /* the difficulty setting in force */
extern Uint8 DAT_8c174e1c;              /* the player-stock setting in force */
extern char *DAT_8c0de710[4][2];        /* the extend settings' lines */
extern char DAT_8c115744[];             /* the strings of this page and the others near it (the file 8C0D2CD0 is in) */
extern char *DAT_8c11573c[2];           /* "1-PLAYER", "2-PLAYERS": copied to the stack by the draw */

#define STR(off) (DAT_8c115744 + (off))

typedef struct PlayerNames {
    char *name[2];
} PlayerNames;

/* the stage's state by byte offset: +0x18 set for two players (the page's title; the set shown is then 2, the two players' together), +0x1B the
   one-player page's chosen score set, +0x5C and +0x5D each player's chapters with a full chain, +0x78 the scores (a
   word each, 48 bytes a set, 8 a chapter), +0x7E the chains (a halfword each, in the same places), +0xAE the second
   player's chains */
#define SB(off) (*(Uint8 *)((Uint8 *)&stage_state_q + (off)))
#define SW(off) (*(Uint32 *)((Uint8 *)&stage_state_q + (off)))
#define SH(off) (*(Uint16 *)((Uint8 *)&stage_state_q + (off)))

/* 8C0D2CD0: the play-data page, drawn down the screen with text_draw at side_pos places: the work's count (+1) is
   the sprites' alpha. The set shown is the stage's +0x1B for one player (2 for two) */
void play_data_draw(void *work)
{
    PlayerNames names = *(PlayerNames *)DAT_8c11573c;
    char buf[32];
    NJS_POINT3 pos;
    Float y;
    Sint32 i;
    Uint8 set;

    if (SB(0x18) == 0) {
        set = SB(0x1B);
    } else {
        set = 2;
    }
    pos.z = 1.0017f;
    y = -248.0f;
    side_pos(1, (NJS_POINT2 *)&pos, 0.0f, y);
    *((Uint8 *)&draw_color_a + 3) = ((Uint8 *)work)[1];
    sprintf(buf, STR(0x191), names.name[SB(0x18)]);
    text_draw(0x20000500, buf, (SpritePos *)&pos, 0);
    y += 40.0f;
    side_pos(1, (NJS_POINT2 *)&pos, -200.0f, y);
    text_draw(0x20000400, STR(0x1A6), (SpritePos *)&pos, 0);
    side_pos(1, (NJS_POINT2 *)&pos, 200.0f, y);
    text_draw(0x20000600, DAT_8c0de740[DAT_8c174e18], (SpritePos *)&pos, 0);
    y += 20.0f;
    side_pos(1, (NJS_POINT2 *)&pos, -200.0f, y);
    text_draw(0x20000400, STR(0x1B1), (SpritePos *)&pos, 0);
    side_pos(1, (NJS_POINT2 *)&pos, 200.0f, y);
    text_draw(0x20000600, DAT_8c0de710[DAT_8c174e10][0], (SpritePos *)&pos, 0);
    y += 16.0f;
    if (DAT_8c0de710[DAT_8c174e10][1] != 0) {
        side_pos(1, (NJS_POINT2 *)&pos, 200.0f, y);
        text_draw(0x20000600, DAT_8c0de710[DAT_8c174e10][1], (SpritePos *)&pos, 0);
    }
    y += 20.0f;
    side_pos(1, (NJS_POINT2 *)&pos, -200.0f, y);
    text_draw(0x20000400, STR(0x1B8), (SpritePos *)&pos, 0);
    side_pos(1, (NJS_POINT2 *)&pos, 200.0f, y);
    sprintf(buf, STR(0x16C), DAT_8c174e1c);
    text_draw(0x20000600, buf, (SpritePos *)&pos, 0);
    if (SB(0x18) == 0) {
        if (SB(0x5C) + SB(0x5D) == 5 && (g_frame & 0x3F) < 0x20) {
            side_pos(1, (NJS_POINT2 *)&pos, 0.0f, y + 40.0f);
            text_draw(0x20000500, STR(0x1DD), (SpritePos *)&pos, 0);
        }
    } else if (SB(0x5C) == 5 && SB(0x5D) == 5 && (g_frame & 0x3F) < 0x20) {
        side_pos(1, (NJS_POINT2 *)&pos, 0.0f, y + 40.0f);
        text_draw(0x20000500, STR(0x1C5), (SpritePos *)&pos, 0);
    }
    y += 80.0f;
    side_pos(1, (NJS_POINT2 *)&pos, -200.0f, y);
    text_draw(0x20000400, STR(0x1F4), (SpritePos *)&pos, 0);
    side_pos(1, (NJS_POINT2 *)&pos, 200.0f, y);
    sprintf(buf, STR(0x16C), SW(0x78 + set * 48));
    text_draw(0x20000600, buf, (SpritePos *)&pos, 0);
    y += 20.0f;
    for (i = 1; i < 6; i++) {
        y += 24.0f;
        if (i == 5) {
            sprintf(buf, STR(0x200));
        } else {
            sprintf(buf, STR(0x20E), i);
        }
        side_pos(1, (NJS_POINT2 *)&pos, -184.0f, y);
        text_draw(0x20000400, buf, (SpritePos *)&pos, 0);
        side_pos(1, (NJS_POINT2 *)&pos, 200.0f, y);
        sprintf(buf, STR(0x16C), SW(0x78 + set * 48 + i * 8));
        text_draw(0x20000600, buf, (SpritePos *)&pos, 0);
        y += 16.0f;
        side_pos(1, (NJS_POINT2 *)&pos, 200.0f, y);
        if (set == 2) {
            sprintf(buf, STR(0x219), SH(0x7E + i * 8), SH(0xAE + i * 8));
        } else {
            sprintf(buf, STR(0x22B), SH(0x7E + set * 48 + i * 8));
        }
        text_draw(0x20000600, buf, (SpritePos *)&pos, 0);
        y += 20.0f;
    }
}

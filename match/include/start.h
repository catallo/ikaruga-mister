/* start.h: a game's start: the players joining and their numbers set up, the title's fade and Start button,
   the menus' cursor and stack (match/src/start.c).
   The structs here are this file's views of variables other headers also describe (script.h's StageState,
   title.h's Menu and TitleWork), with the fields these routines use; they have names of their own so that a
   file may include this header with those. When the views are merged, these go. */
#ifndef START_H
#define START_H

#include "sdk.h"
#include "sprite.h"

typedef struct StageRecord {        /* 8 bytes: six for each player (and a third set), cleared at a start */
    Sint32 unk_00;
    Sint16 unk_04;
    Sint16 unk_06;
} StageRecord;

typedef struct StagePlay {          /* stage_state_q (8C1E7D24, script.h's StageState); [2]: the two players' */
    Uint8 power[2];                 /* +0x00 the power gauge: 0 at the start */
    Uint8 lives[2];                 /* +0x02 the ships in stock: the stock setting (DAT_8c174e1c) - 1 */
    Uint8 unk_04[2];
    Uint8 unk_06[2];                /* up to 9 of it is copied to unk_68 by player_init */
    Uint8 unk_08[2];
    Uint8 chain[2];                 /* +0x0A */
    Uint8 rotate[2];                /* +0x0C player_join: the backup's control setting (+0x15) */
    Uint8 buttons[3][2];            /* +0x0E player_join: the backup's three buttons (+0x16 to +0x18) */
    Uint8 next_mode;                /* +0x14 */
    Uint8 section;                  /* +0x15 counted by script op 0x06; 0 at a start */
    Uint8 waits;                    /* +0x16 */
    Uint8 unk_17;                   /* game_reset: 1 if DAT_8c174e20 is set (started from the practice) */
    Uint8 unk_18;
    Uint8 unk_19[2];
    Uint8 player;                   /* +0x1B the player who joined last (player_join) */
    Sint8 unk_1c[6];                /* stage_marks_reset: -1 */
    Uint8 continues;                /* +0x22 */
    Uint8 continue_timer;           /* +0x23 */
    Uint8 over[2];                  /* +0x24 frames of "GAME OVER" left on the player's side (credit_msg_draw) */
    Uint8 flags_26;
    Uint8 playing;                  /* +0x27 bit (1 << player): being played; no credit message on that side */
    Uint8 no_join;                  /* +0x28 not 0 or the player's bit: no joining ("PLEASE WAIT") */
    Uint8 no_pause;                 /* +0x29 no pause, no continue screen; no credit messages either */
    Uint8 unk_2a[0x32];             /* +0x40 is stage_pos (NOTES.md) */
    Uint8 unk_5c[2];
    Sint16 chains[2];               /* +0x5E */
    Sint16 chain_max[2];            /* +0x62 */
    Uint8 unk_66[2];
    Sint32 score[2];                /* +0x68 player_init: unk_06 (at most 9) */
    Sint32 extend_at[2];            /* +0x70 the score of the next extra ship, -1 none (player_init) */
    StageRecord rec[3][6];          /* +0x78 */
} StagePlay;

typedef struct MenuPos {
    Uint8 cursor;                   /* the line chosen */
    Uint8 state;                    /* the title's menu state (title.h's Menu) */
} MenuPos;

typedef struct MenuStack {          /* DAT_8c1e7d14 (title.h's Menu): the menu now and those it came from */
    Uint8 depth;
    MenuPos stack[4];
    MenuPos now;
} MenuStack;

typedef struct TitleFade {          /* the title task's work (title.h's TitleWork), as these routines see it */
    Sint8 loaded;                   /* 1: bank 2 loaded; the title is drawn */
    Uint8 unk_01;
    Uint16 frames;
    Uint16 timer;                   /* +0x04 frames without a start: past 900 the attract's demo */
    Uint8 fade;                     /* +0x06 the darkness the fade goes to */
    Uint8 next_mode;                /* +0x07 the scene to go to: 5 mode select; the demos 11, 6, 7 in turn */
    Uint8 coin_sound;               /* +0x08 1 once the "may start" sound has played: then no demo */
    Uint8 unk_09[0xF];
    Uint8 fade_now;                 /* +0x18 the darkness now (0-255): 10 a frame towards fade */
} TitleFade;

extern StagePlay stage_state_q;
extern MenuStack DAT_8c1e7d14;
extern Uint8 DAT_8c174e10;          /* the extend setting in force: 0 none, 1-3 2, 3 and 6 million */
extern Uint8 DAT_8c174e1c;          /* the player-stock setting in force */
extern Uint8 DAT_8c174e20;          /* 1: the game was started from the practice */
extern char DAT_8c0ded4c[];         /* the strings of the source file 8C080B04 is in (title.h) */
extern char *DAT_8c0de740[4];       /* the difficulties' names */
extern char *DAT_8c0de710[4][2];    /* the extend settings' text, one or two lines */
extern SpritePos DAT_8c0de750[2], DAT_8c0de778[2], DAT_8c0de7a0[2], DAT_8c0de7c8[2];

void attract_begin(void);
void stage_marks_reset(void);
void player_join(Sint32 p);
void menu_reset(void);
void settings_draw(void);
void title_fade_draw(TitleFade *w);
void menu_push(void);
void menu_pop(void);
void menu_cursor(Sint32 unused, Uint8 lo, Uint8 hi);
void game_reset(void);
void title_start_input(TitleFade *w);
void player_stats_clear(Sint32 p);
void player_init(Sint32 p);

#endif

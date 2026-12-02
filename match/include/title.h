/* title.h: the title scene and its menus (match/src/title.c): the title's task, the menu (arcade, practice,
   ranking and the operator's pages: book-keeping, config, CRT test, sound test). The routines of the title
   below 8C0810D8 (the title screen itself, the menu's stack and cursor, a player's start) are another file's. */
#ifndef TITLE_H
#define TITLE_H

#include "sdk.h"

/* The game's source file of the boot, the title and the players' state pools its strings from 8C0DED4C
   (-str pool: one block for the whole file, which reaches from the boot's routines to the data tables after
   8C0D571C), and its code takes a string as that block's address plus an offset. Our files are parts of that
   file, so a string literal here would go into a block of our own at another offset; the block is named
   instead and its strings taken by offset, which gives the game's code. When the whole file is one source, these
   become the literals the comments show. */
extern char DAT_8c0ded4c[];
#define TSTR(off) (DAT_8c0ded4c + (off))

typedef struct TitleWork {          /* the title task's work, 0x20 bytes (mode02_title) */
    Sint8 loaded;                   /* 1 once bank 2 (TITLE) is loaded */
    Uint8 unk_01;
    Uint16 frames;                  /* frames drawn */
    Uint16 timer;                   /* frames since the menu was left (state 7 waits 26) */
    Uint8 fade;                     /* the fade's level to reach: 0xA0 over the menu, 0xFF to leave */
    Uint8 next_mode;                /* the scene to start when the menu is left */
    Uint8 coin_sound;               /* 1 once the "may start" sound has played */
    Uint8 snd_file;                 /* sound test: the bank file (snd_test_files), 0-7 */
    Uint8 snd_midi;                 /* sound test: the MIDI sound */
    Uint8 snd_shot;                 /* sound test: the one-shot */
    Uint8 stage;                    /* practice: the stage, 0-4 */
    Uint8 stage_part;               /* practice: given to stage_state_q.part */
    Uint8 unk_0e[10];
    Uint8 fade_now;                 /* the fade's level now (8C080C34 steps it to fade) */
    Uint8 unk_19[3];
    Uint32 unk_1c;
} TitleWork;

typedef struct Menu {               /* 8C1E7D14: where the title's menus are */
    Uint8 depth;                    /* how many are on the stack */
    Uint8 stack[4][2];              /* each: cursor, state (8C080CF8 pushes, 8C080D20 pops) */
    Uint8 cursor;                   /* the line chosen */
    Uint8 state;                    /* 0 the title, 1 the menu, 2 book-keeping, 3 config, 4 CRT test, 5 sound
                                       test, 6 leaving (the fade starts), 7 waiting for the fade, then g_mode */
} Menu;

typedef struct Backup {             /* 8C1E4044: the settings and the book-keeping (the backup's) */
    Uint8 unk_00[0x10];
    Uint8 screen;                   /* +0x10 0 ROTATE, 1 NORMAL */
    Uint8 stereo;                   /* +0x11 0 MONO, 1 STEREO */
    Uint8 stock;                    /* +0x12 ships at the start, 1-9 */
    Uint8 difficulty;               /* +0x13 EASY, NORMAL, HARD, USER SELECT */
    Uint8 extend;                   /* +0x14 NONE, TYPE 1-3 */
    Uint8 control;                  /* +0x15 NORMAL, ROTATE */
    Uint8 buttons[3];               /* +0x16 shot, change, power release: A B C X Y Z L R (S+C) */
    Uint8 unk_19;                   /* mode_start reads it */
    Uint8 unk_1a[0x3C1C - 0x1A];
    Uint32 games;                   /* +0x3C1C NUMBER OF GAMES */
    Uint32 play_time;               /* +0x3C20 seconds */
    Uint32 longest;                 /* +0x3C24 */
    Uint32 total;                   /* +0x3C28 (the average's: shown as total / games, but only when games is 0) */
    Uint32 shortest;                /* +0x3C2C -1: none yet */
    Uint32 histogram[21];           /* +0x3C30 games by minutes played, 0-19 and over */
} Backup;

typedef struct SndTestFile {        /* a bank file as the sound test lists it */
    char *name;                     /* SFX_*.BIN */
    Uint16 bank;                    /* the bank file's number (a sound's high byte) */
    Uint16 nmidi;
    Uint16 nshot;
    char **midi_names;
    char **shot_names;
} SndTestFile;

typedef struct StageState {         /* stage_state_q (8C1E7D24): only the fields known here */
    Uint8 unk_00[2];
    Uint8 lives[2];                 /* +0x02 each player's ships in stock: an extend adds one */
    Uint8 unk_04[2];
    Uint8 unk_06[2];                /* +0x06 (0xFF: left alone by players_add_06) */
    Uint8 unk_08[2];                /* +0x08 what players_add_06 adds */
    Uint8 unk_0a[0x15 - 0x0A];
    Uint8 part;                     /* +0x15 the practice's choice (the title sets it; 0 for the arcade) */
    Uint8 unk_16[0x26 - 0x16];
    Uint8 unk_26;                   /* +0x26 counted down by players_dec_26 (the script's ops count it) */
    Uint8 unk_27[0x68 - 0x27];
    Uint32 score[2];                /* +0x68 */
    Uint32 extend_at[2];            /* +0x70 the score of the next extend; -1: no more */
} StageState;

extern StageState stage_state_q;
extern Uint8 DAT_8c174e10;          /* the extend setting in force (FUN_8c07fbac copies the backup's) */
extern Uint8 DAT_8c174e20;          /* 1: the game was started from the practice */
extern Uint8 DAT_8c1e7d20;          /* which players were in (DAT_8c174e4c), kept by players_hold */
extern Menu DAT_8c1e7d14;
extern Backup DAT_8c1e4044;
extern Uint32 DAT_8c1e7d0c[2];      /* each player's pad as 8C07FD70 makes it: pressed, and repeated while held */
extern SndTestFile *snd_test_files[8];
extern char *DAT_8c0de740[4];       /* EASY, NORMAL, HARD, USER SELECT (8C080B04's too) */
extern char *extend_names[4];
extern char *title_menu_items[8];
extern char *config_items[10];
extern char *screen_names[2];
extern char *stereo_names[2];
extern char *control_names[2];
extern char *button_names[9];
extern char *bookkeeping_items[27];
extern char *snd_test_items[3];

void title_menu(TitleWork *w);
void option_step(Uint8 *v, Uint8 max);
void title_config(TitleWork *w);
void time_split(Uint32 t, Uint32 *d, Uint32 *h, Uint32 *m, Uint32 *s);
void title_bookkeeping(TitleWork *w);
void crt_quad(Uint32 col, Float x, Float y, Float w, Float h);
void title_crt(TitleWork *w);
void title_sound(TitleWork *w);
void title_draw(TitleWork *w);
Sint32 mode02_title(void);
void score_add(Uint8 pl, Sint32 n);
void players_add_06(Uint8 pl);
void players_dec_26(void);
void players_hold(void);
void players_restore(void);

#endif

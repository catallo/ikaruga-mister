/* rank.h: the name entry and the ranking table (match/src/rank.c, entry.c): the name the player types, its codes
   and characters, the three labels SP, BS, ED under the letters, and the table of the best scores. NOTES.md,
   "The game's top level" (the scene after a game). */
#ifndef RANK_H
#define RANK_H

#include "sdk.h"

/* the name entry's work: the ranking task's (8C0850C4 makes the state, the frames and the timer; not in these files) */
typedef struct NameWork {
    Uint8 state;                    /* +0: the ranking's state (rank_enter adds 1) */
    Uint8 unk_01;
    Uint8 pl;                       /* +2: the player (0 or 1) */
    Uint8 unk_03;
    Uint16 frames;                  /* +4: the ranking's frames (rank_enter clears them) */
    Uint16 timer;                   /* +6 */
    Uint8 letter;                   /* +8: the letter under the cursor, a code: 0x41 A to 0x5A Z, 0x5B-0x64 digits,
                                       0x65-0x6B ! ? @ # $ % &, 0x6C space, 0x6D BS, 0x6E ED */
    Uint8 blink;                    /* +9: 1 after a letter is taken back (the controls then pick BS or ED) */
    Uint8 cursor;                   /* +10: the name's letter being chosen (0-2); 3 the controls */
    Uint8 name[3];                  /* +11: the name */
    Uint8 nul;                      /* +14: 0 (the name is a C string) */
} NameWork;

/* the ranking table: 3 sets (DAT_8c174e18 * 0xF00), 12 boards of 20 entries, 16 bytes an entry (rank_insert) */
typedef struct RankEntry {
    Uint32 score;                   /* +0 */
    Uint16 unk_04;                  /* +4: the record's +6 */
    Uint16 unk_06;                  /* +6: the record's +4 */
    Uint8 stage;                    /* +8: the stage the score is from (5: the last); 0xFF on boards 1-5 */
    Uint8 name[3];                  /* +9 */
    Uint8 date[4];                  /* +12: the year's last digit, the month, the day */
} RankEntry;

void rank_insert(Uint32 pl, Uint8 *name);                       /* 8C084178 */
void name_fix(NameWork *w);                                     /* 8C084554 */
void rank_enter(Uint32 pl, NameWork *w);                        /* 8C0846B0 */
Uint32 name_char(Uint32 c);                                     /* 8C0846E8 */
Uint32 name_code(Uint32 c);                                     /* 8C084764 */
void name_draw_sp(Uint32 flags, Float x, Float y);              /* 8C0847AC */
void name_draw_bs(Uint32 flags, Float x, Float y);              /* 8C084830 */
void name_draw_ed(Uint32 flags, Float x, Float y);              /* 8C0848B4 */
void rank_draw(NameWork *w, Uint32 flags);                      /* 8C08493C */
void name_back(NameWork *w);                                    /* 8C084EE4 */
void name_next(NameWork *w);                                    /* 8C084F2C */
void name_finish(NameWork *w);                                  /* 8C084F8C */
void name_input(NameWork *w);                                   /* 8C084FCC */

#endif

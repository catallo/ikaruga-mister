/* credits.h: the ending's credits (match/src/credits.c): the credits' rows and task, the ENDING bank and mode 12. */
#ifndef CREDITS_H
#define CREDITS_H

#include "sdk.h"

typedef struct CreditRow {      /* 0x14 bytes: a row of the credits' table (credits_rows) */
    Float x;                    /* +0x00: its place across; -1 at the table's end */
    Float gap;                  /* +0x04: added to the scroll's y for the next row */
    Uint32 flags;               /* +0x08: sprite flags; bit 1 picks the sprite font for a text (mode 0) */
    Sint32 mode;                /* +0x0C: 0 a text, 1 a sprite */
    void *arg;                  /* +0x10: the text (mode 0), or the sprite's id (mode 1) */
} CreditRow;

typedef struct CreditWork {     /* the credits' task's work (0xC bytes, credits_update and credits_draw) */
    Sint32 phase;               /* +0x00: 0 starts, 1 scrolls, 2 the end's fade, 3 a press's fade (scrolls while it runs) */
    CreditRow *row;             /* +0x04: the first row on the screen */
    Float y;                    /* +0x08: that row's y (320 at the start, up by 0.5 a frame) */
} CreditWork;

extern CreditRow credits_rows[37];      /* 8C114DA0: the credits' rows, the last one with x -1 */

void credits_draw(void *work);          /* 8C0D190C: the rows on the screen (a task's draw) */
void credits_update(void *work);        /* 8C0D1AC4: the scroll (a task's update) */
Sint32 ending_bank_load(Sint32 async);  /* 8C0D1C74: the bank ENDING */
Sint32 mode12_handler(void);            /* 8C0D1C94: mode 12, the ending's scene */

#endif

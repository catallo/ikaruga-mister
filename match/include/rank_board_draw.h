/* rank_board_draw.h: the ranking task's draw (match/src/rank_board_draw.c): the "RANKING" page with its two lists of 21 rows. The
   task's update is at 8C0D3308, its work (0x21C bytes, made by mode04_handler) is this. */
#ifndef RANK_BOARD_DRAW_H
#define RANK_BOARD_DRAW_H

#include "sdk.h"
#include "rank_rows.h"

typedef struct RankBoard {
    RankRow rows[2][RANK_ROWS];     /* +0x000: the two lists' rows (0x1F8 bytes) */
    Uint16 phase;                   /* +0x1F8: the page's phase (4: the lists are shown, waiting for a press) */
    Uint16 turn;                    /* +0x1FA: the sliding bar's side (0 left, 2 right; 1 and 3 none) */
    Sint16 cat[2];                  /* +0x1FC: each list's chapter or total (0 ALL, 1 to 5 chapters of one player, 6 ALL of two...; -1 no list) */
    Sint16 set[2];                  /* +0x200: each list's difficulty (0 EASY, 1 NORMAL, 2 HARD) */
    Uint16 unk_204;
    Uint16 hold;                    /* +0x206: 0 while the page waits for a choice */
    Float panel;                    /* +0x208: the bar's place */
    Uint8 unk_20c[4];
    Uint8 shown;                    /* +0x210: a game is set (the arrows show) */
    Uint8 unk_211[3];
    Uint8 demo;                     /* +0x214: the demo's game */
    Uint8 unk_215[3];
    Uint8 count;                    /* +0x218: frames, the blink of the arrows */
    Uint8 unk_219[3];
} RankBoard;

void rank_board_draw(RankBoard *w);        /* 8C0D2188 */

#endif

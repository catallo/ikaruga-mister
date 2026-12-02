/* rank_board_update.h: the ranking task's update (match/src/rank_board_update.c): the work (0x21C bytes, made by mode04_handler) is
   rank_board_draw.h's RankBoard, here with every field the update uses named. */
#ifndef RANK_BOARD_UPDATE_H
#define RANK_BOARD_UPDATE_H

#include "sdk.h"
#include "rank_rows.h"

typedef struct RankBoardUpd {
    RankRow rows[2][RANK_ROWS];     /* +0x000: the two lists' rows (0x1F8 bytes) */
    Uint16 phase;                   /* +0x1F8: 0 start, 1 wait, 2 first page, 3 the bar slides, 4 the lists are shown, 5 leave */
    Uint16 turn;                    /* +0x1FA: the bar's side (0 coming in from the left, 1 waits, 2 going out to the right, 3 waits); 0 to 3 only */
    Sint16 cat[2];                  /* +0x1FC: each list's chapter or total (-1 no list) */
    Sint16 set[2];                  /* +0x200: each list's difficulty */
    Uint16 which;                   /* +0x204: the list the next page goes to (0 or 1) */
    Uint16 hold;                    /* +0x206: 1 once the scene is leaving */
    Float panel;                    /* +0x208: the bar's place */
    Sint32 wait;                    /* +0x20C: frames the bar waits */
    Uint8 shown;                    /* +0x210: a game is set (the arrows show) */
    Uint8 unk_211;
    Uint16 idle;                    /* +0x212: frames without a press (once a game is set) */
    Uint8 demo;                     /* +0x214: the demo's game */
    Uint8 unk_215;
    Uint16 intro;                   /* +0x216: frames of phase 1 */
    Uint8 count;                    /* +0x218: frames, the blink of the arrows */
    Uint8 unk_219[3];
} RankBoardUpd;

void rank_board_update(RankBoardUpd *w);        /* 8C0D3308 */

#endif

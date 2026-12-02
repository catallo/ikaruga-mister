/* rank_rows.h: the ranking's rows (match/src/rank_rows.c): 21 rows of 12 bytes, each with a state, its place and two
   levels, that slide in and out as the ranking's list comes up. */
#ifndef RANK_ROWS_H
#define RANK_ROWS_H

#include "sdk.h"

#define RANK_ROWS 21

typedef struct RankRow {        /* 12 bytes */
    Uint16 state;               /* +0: 0 waits, 1 slides in, 2 holds, 3 shown, 4 slides out (rank_rows_slide) */
    Uint16 unk_02;
    Float y;                    /* +4: the row's place (rank_rows_near) */
    Uint8 alpha;                /* +8: its level, 0 to 255 (0 when it is not shown) */
    Uint8 slide;                /* +9: its slide, 0 to 255 */
    Uint8 unk_0A[2];
} RankRow;

void rank_rows_reset(RankRow *r);                       /* 8C0D2048 */
void rank_rows_near(Float top, Float height, RankRow *r);   /* 8C0D2088 */
void rank_rows_slide(RankRow *r);                       /* 8C0D20E0 */

#endif

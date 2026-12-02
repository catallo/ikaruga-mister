/* score.h: the players' scores and chains for the ranking (match/src/score.c): a stage's record of each player,
   the two players together, and whether the score makes a board. NOTES.md, "The game's top level" (the stage's
   end) and "Stage scripts" (stage_state_q). */
#ifndef SCORE_H
#define SCORE_H

#include "sdk.h"

/* one record: a score with the chains made and the longest chain. Records of a stage's score are 8 bytes, six a
   group; groups 0 and 1 are the two players, group 2 the two together (8C1E7D9C: the stage state's +0x78) */
typedef struct ScoreRec {
    Uint32 score;                   /* +0 */
    Uint16 chains;                  /* +4: the chains made */
    Uint16 chain_max;               /* +6: the longest chain */
} ScoreRec;

extern ScoreRec score_recs[3][6];   /* 8C1E7D9C: [0] player 1's records, [1] player 2's, [2] the two together */
extern Uint32 score_total[2];       /* 8C1E7D8C: each player's score (the game's total) */

Sint32 score_units_add(Sint32 a, Sint32 b);           /* 8C085208 */
void score_record_stage(Uint32 pl);             /* 8C085250 */
void score_both(void);                          /* 8C08531C */
Uint32 rank_check(Uint32 pl);                   /* 8C0853E8 */

#endif

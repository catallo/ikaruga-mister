/* score.c: the scores for the ranking: the sum of two scores with the units kept (score_add), a player's record of
   each stage (score_record_stage), the two players' records together (score_both) and whether a player's score
   makes one of the boards (rank_check). NOTES.md, "The game's top level". */
#include "sdk.h"
#include "game.h"
#include "script.h"
#include "backup.h"
#include "score.h"

Uint32 __l_modu(Uint32 a, Uint32 b);   /* CodeWarrior's run-time remainder, as % compiles to */
void FUN_8c080a58(void);                /* the stage's ranking state reset (stage_state_q +0x1C, +0x1D.. to 0) */

/* 8C1E4060 is backup.rank (the ranking table: 3 sets of 12 boards of 20 entries, 16 bytes each) */
extern Uint8 DAT_8c1e4060[];
extern Uint8 DAT_8c174e18;              /* the ranking's set of boards (0, 1, 2) */
extern Uint8 DAT_8c1e7d40[];            /* each board's rank for the new score (0xFF: none), 6 of them */
extern Uint8 DAT_8c1e7d3c;              /* the stage state's unk_18 (see stage_state_q) */
extern Uint8 DAT_8c1e7d4c;              /* stage_state_q +0x28: no joining */
extern Uint8 DAT_8c1e7d4e;              /* stage_state_q +0x2A: a player's flag, bit per player (pl ^ 1) */
extern Uint8 DAT_8c174e4c;              /* the game is being played (not a continue) */

/* 8C085208: the sum of two scores, units kept: the units of each added, 9 at most (no carry into the tens), the
   tens of both added */
Sint32 score_units_add(Sint32 a, Sint32 b)
{
    Uint32 ua = __l_modu((Uint32)a, 10);
    Uint32 ub = __l_modu((Uint32)b, 10);
    Uint32 u = (ua & 0xFF) + (ub & 0xFF);
    if ((u & 0xFF) > 9) u = 9;
    return (u & 0xFF) + (a - (ua & 0xFF)) + (b - (ub & 0xFF));
}

/* 8C085250: a player's record of the stage just played (pl): its score is the game's total less the scores of the
   stages before it, its chains likewise; its longest chain is the player's; record 0 is the stage's start */
void score_record_stage(Uint32 pl)
{
    Uint32 i;
    Sint32 sum_score = 0;
    Sint16 sum_chains = 0;
    Uint8 b = g_mode_prev - 5;

    pl &= 0xFF;
    score_recs[pl][0].score = score_total[pl];
    score_recs[pl][0].chains = stage_state_q.chains[pl];
    score_recs[pl][0].chain_max = 0;
    if (b > 1) {
        for (i = 1; i < b; i++) {
            sum_chains += score_recs[pl][i].chains;
            sum_score += score_recs[pl][i].score;
        }
    }
    score_recs[pl][b].score = score_total[pl] - sum_score;
    score_recs[pl][b].chains = stage_state_q.chains[pl] - sum_chains;
    score_recs[pl][b].chain_max = stage_state_q.chain_max[pl];
}

/* 8C08531C: the two players' records together: the first record of each player is the game's start (the total
   and the chains as they are), and each of the six records of the two is the two players' added (score_add) */
void score_both(void)
{
    Uint32 i;

    score_recs[0][0].score = score_total[0];
    score_recs[0][0].chains = stage_state_q.chains[0];
    score_recs[0][0].chain_max = 0;
    score_recs[1][0].score = score_total[1];
    score_recs[1][0].chains = stage_state_q.chains[1];
    score_recs[1][0].chain_max = 0;
    for (i = 0; i < 6; i++) {
        score_recs[2][i].score = score_units_add(score_recs[0][i].score, score_recs[1][i].score);
        score_recs[2][i].chains = score_recs[0][i].chains + score_recs[1][i].chains;
        score_recs[2][i].chain_max = score_recs[0][i].chain_max + score_recs[1][i].chain_max;
    }
}

/* 8C0853E8: does a player's score make a board? Players alone (unk_18 0): the records of the player against the
   six boards 0-5 of the set, and the rank of each board it makes is put in DAT_8c1e7d40 (returns 1 if any). Joined
   (unk_18 1): the two players' together against boards 6-11, ranks in DAT_8c1e7d40 too. Nothing is done when the
   game does not allow it: no joining, a continue, or the other player's bit in flags 0x2A */
Uint32 rank_check(Uint32 pl)
{
    Uint32 found = 0, k, e;
    Uint32 set = DAT_8c174e18;

    if (stage_state_q.unk_18 == 0) {
        FUN_8c080a58();
        pl &= 0xFF;
        score_recs[pl][0].score = score_total[pl];
        score_recs[pl][0].chains = stage_state_q.chains[pl];
        score_recs[pl][0].chain_max = 0;
        for (k = 0; k < 6; k++) {
            for (e = 0; e < 20; e++) {
                if (*(Uint32 *)(DAT_8c1e4060 + set * 0xF00 + k * 0x140 + e * 16) < score_recs[pl][k].score) {
                    DAT_8c1e7d40[k] = (Uint8)e;
                    found = 1;
                    break;
                }
            }
        }
    } else {
        if (DAT_8c1e7d4c != 0) return 0;
        if (g_mode_prev != 12) {
            Uint8 bit;
            if (DAT_8c174e4c != 0) return 0;
            bit = (Uint8)(1 << ((pl ^ 1) & 0x1F));
            if ((DAT_8c1e7d4e & bit) != 0) return 0;
        }
        FUN_8c080a58();
        score_both();
        for (k = 6; k < 12; k++) {
            for (e = 0; e < 20; e++) {
                if (*(Uint32 *)(DAT_8c1e4060 + set * 0xF00 + k * 0x140 + e * 16) < score_recs[2][k - 6].score) {
                    DAT_8c1e7d40[k - 6] = (Uint8)e;
                    found = 1;
                    break;
                }
            }
        }
    }
    return found;
}

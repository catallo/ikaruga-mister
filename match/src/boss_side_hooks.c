/* boss_side_hooks.c: a boss side's model-node routines and its end (set in boss_side.c): node 3's before does nothing,
   node 4's before turns the node about Y by the side's angle (+0x70, less half a turn), and the side's end clears
   DAT_8c200df8 (the side in use) and closes its model (model_nodes_close of the work's +0x78). */
#include "sdk.h"
#include "model.h"
#include "boss_side_hooks.h"

extern void *DAT_8c200df8;              /* 8C200DF8: the boss side in use (boss_side_make sets it, or 0) */

/* 8C0AD374: node 3's before routine: nothing */
void boss_side_before_none(void *arg)
{
}

/* 8C0AD378: node 4's before: turned about Y (njRotateY with no matrix) by the side's angle at +0x70, less 0x8000 */
void boss_side_turn_before(Uint8 *w)
{
    njRotateY(0, *(Sint32 *)(w + 0x70) - 0x8000);
}

/* 8C0AD5AC: the side's end: DAT_8c200df8 = 0, then its model closed (the nodes at the work's +0x78) */
void boss_side_end(Uint8 *w)
{
    DAT_8c200df8 = 0;
    model_nodes_close(*(ModelNode **)(w + 0x78));
}

/* boss2_hooks.h: the second boss's node and hit routines (match/src/boss2_hooks.c) */
#ifndef BOSS2_HOOKS_H
#define BOSS2_HOOKS_H

#include "sdk.h"

void boss2_node0_before(Uint8 *w);     /* 8C0A1EE0 */
void boss2_node1_before(Uint8 *w);     /* 8C0A1EC0 */
void boss2_node2_before(Uint8 *w);     /* 8C0A1ED0 */
void boss2_node5_before(Uint8 *w);     /* 8C0A19E0 */
void boss2_node6_before(Uint8 *w);     /* 8C0A1CAC */
void boss2_node7_before(Uint8 *w);     /* 8C0A1DD4 */
void boss2_node8_before(Uint8 *w);     /* 8C0A1B0C */
void boss2_hit_a(Uint8 *w);            /* 8C0A1E98 */
void boss2_hit_b(Uint8 *w);            /* 8C0A1EAC */

#endif

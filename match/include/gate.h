/* gate.h: the two gates of the stage (match/src/gate.c); gate_make starts both */
#ifndef GATE_H
#define GATE_H

#include "sdk.h"

void gate_a_draw(void *work);                   /* 8C0B1EC0 */
void gate_a_update(void *work);                 /* 8C0B1F60 */
void gate_b_draw(void *work);                   /* 8C0B1F88 */
void gate_b_update(void *work);                 /* 8C0B2030 */
void gate_make(void);                           /* 8C0B2058 */

#endif

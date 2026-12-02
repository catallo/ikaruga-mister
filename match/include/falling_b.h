/* falling_b.h: a family B part that falls (match/src/falling_b.c): made from a record with a speed and a drift */
#ifndef FALLING_B_H
#define FALLING_B_H

#include "sdk.h"
#include "part.h"

void falling_b_make(Float *src);                /* 8C0B1DCC */
Sint32 falling_b_step(void *work);              /* 8C0B1D90 */

#endif

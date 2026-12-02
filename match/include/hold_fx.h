/* hold_fx.h: the holding task's effects at a side (match/src/hold_fx.c): its two spins at its glows, and its burst wave.
   Both read the work of match/include/hold_side.h (HoldWork) and the fields past it that hold_draw.h names. */
#ifndef HOLD_FX_H
#define HOLD_FX_H

#include "sdk.h"
#include "hold_side.h"

void hold_spin_make(HoldWork *w, Uint32 k);             /* 8C0CF5CC: side k's two spins, one at each glow (spin_create, flags by colour) */
void hold_burst_wave(HoldWork *w, Uint32 k);            /* 8C0CF6A0: side k's burst wave (wave_create, 31 segments) at its place */

#endif

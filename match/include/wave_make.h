/* wave_make.h: two ways a wave of 31 segments is made at a place (match/src/wave_make.c), each from a WaveSpec (wave_fx.h):
   a flash that grows and brightens, and a fade that waits and then goes out. */
#ifndef WAVE_MAKE_H
#define WAVE_MAKE_H

#include "sdk.h"

#ifdef __MWERKS__
void wave_flash_make(Uint32 bank, Float *pos, Sint32 *rot);     /* 8C0CD658 */
void wave_fade_make(Uint32 bank, Float *pos, Sint32 *rot);      /* 8C0CD710 */
#else   /* (the host's return the wave: wave_make.c) */
Wave *wave_flash_make(Uint32 bank, Float *pos, Sint32 *rot);
Wave *wave_fade_make(Uint32 bank, Float *pos, Sint32 *rot);
#endif

#endif

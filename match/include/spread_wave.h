/* spread_wave.h: the two rings a spread makes (match/src/spread_wave.c): each a wave (wave_create, 31 segments) at a place
   and angles, its sprite from the colour byte */
#ifndef SPREAD_WAVE_H
#define SPREAD_WAVE_H

#include "sdk.h"

#ifdef __MWERKS__
void spread_wave_close(Uint32 colour, Float *pos, Sint32 *rot);   /* 8C0C0B34: a ring closing in, its alpha rising */
#else
Wave *spread_wave_close(Uint32 colour, Float *pos, Sint32 *rot);  /* (the host's returns the ring: spread_wave.c) */
#endif
void spread_wave_burst(Uint32 colour, Float *pos, Sint32 *rot);   /* 8C0C0BE4: a ring growing and fading out */

#endif

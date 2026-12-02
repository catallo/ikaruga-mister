/* ring_wave.h: three rings an object makes (match/src/ring_wave.c), each a wave of 63 segments at a place of the work. */
#ifndef RING_WAVE_H
#define RING_WAVE_H

#include "sdk.h"

void ring_wave_a(Uint8 *work, Float speed);     /* 8C0CA42C */
void ring_wave_b(Uint8 *work, Float speed);     /* 8C0CA4F4 */
void ring_wave_c(Uint8 *work);                  /* 8C0CA5B8 */

#endif

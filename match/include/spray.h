/* spray.h: the sprays of an enemy's kill (match/src/spray.c): pieces of debris thrown out (piece_burst), and the
   kill's effects: its chain, its bullets (FUN_8c090394, not yet in this file), its pieces and its bullet ring */
#ifndef SPRAY_H
#define SPRAY_H

#include "sdk.h"

void piece_burst(Float spread, Uint8 *obj, NJS_POINT3 *pos, Uint32 n, Float reach, Float speed);
void kill_fx(Uint32 flags, Uint8 *obj, NJS_POINT3 *pos, Uint32 arg, Float speed, Uint32 n);
void kill_fx_b(Uint32 unused, Uint8 *obj, NJS_POINT3 *pos, NJS_POINT3 *vel, Float speed, Uint32 n);

#endif

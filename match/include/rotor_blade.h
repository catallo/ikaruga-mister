/* rotor_blade.h: a rotor's blade (match/src/rotor_blade.c): a task (list 3, work 0x60) on the rotor's arm, its angle the
   rotor's base angle plus its offset. It waits for the rotor to start it (two pieces made at its places), then ends when
   the rotor's fade is set; its model is drawn in the rotor's matrix. */
#ifndef ROTOR_BLADE_H
#define ROTOR_BLADE_H

#include "sdk.h"
#include "rotor.h"

typedef struct RotorBlade {
    Rotor *rotor;                   /* +0x00: the rotor (its task's header is checked for dying) */
    Uint8 state;                    /* +0x04: 0 waits for the rotor's go, 1 for its fade, 2 ends */
    Uint8 variant;                  /* +0x05: 0 or 1: the places of the two pieces made at state 0 */
    Uint8 pad_06[2];
    Sint32 offset;                  /* +0x08: its angle from the rotor's base */
    Sint32 angle;                   /* +0x0C: its angle about Y (rotor's blade_base + offset) */
    Float matrix[16];               /* +0x10: its matrix (njGetMatrix in rotor_blade_draw) */
    Sint32 part[2];                 /* +0x50: the two pieces made at state 0 (FUN_8c0b5794) */
    Uint8 pad_58[8];
} RotorBlade;

void rotor_blade_update(void *work);                /* 8C0B53C4 */
void rotor_blade_draw(void *work);                  /* 8C0B533C */

#endif

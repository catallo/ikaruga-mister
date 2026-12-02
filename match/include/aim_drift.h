/* aim_drift.h: a part that aims at the ship and drifts off on that heading (match/src/aim_drift.c): a family C part whose
   step is aim_drift_step, made with an 8-byte extra (AimDriftExtra) at +0x74. */
#ifndef AIM_DRIFT_H
#define AIM_DRIFT_H

#include "sdk.h"
#include "part.h"

/* the part's extra (8 bytes, +0x74 of the family C work) */
typedef struct AimDriftExtra {
    Uint16 counter;                 /* +0x00: frames into the current phase (state 0 waits 16, state 1 turns 16 frames) */
    Uint8 unk_02[2];
    Float speed;                    /* +0x04: the drift's speed: 0 when state 2 starts, up 0.05 a frame to 1 */
} AimDriftExtra;

Sint32 aim_drift_step(void *work);           /* 8C0C04A0 */

#endif

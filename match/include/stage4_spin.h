/* stage4_spin.h: a stage 4 spinning part (match/src/stage4_spin.c): the spin's work (0x44 bytes: its matrix, its angle)
   and its routines. */
#ifndef STAGE4_SPIN_H
#define STAGE4_SPIN_H

#include "sdk.h"

typedef struct SpinWork {
    Float matrix[16];               /* +0x00: the spin's matrix (njGetMatrix in its draw) */
    Sint32 angle;                   /* +0x40: its angle about Y (less 8 a frame) */
} SpinWork;

void stage4_spin_parts_draw(void *work);        /* 8C0C1EB4 */
void stage4_spin_parts_update(void *work);      /* 8C0C1EF0 */
void stage4_spin_parts_make(void *spin);        /* 8C0C1F10 */
void stage4_spin_draw(void *work);              /* 8C0C1F48 */
void stage4_spin_update(void *work);            /* 8C0C1F8C */
void stage4_spin_make(void);                    /* 8C0C1F9C */
void stage4_spin_make_jmp(void);                /* 8C0C1FD4 */

#endif

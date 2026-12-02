/* mark.h: the stage marks (match/src/mark.c): a task of 0xC bytes that swings and draws its marks along the stage. */
#ifndef MARK_H
#define MARK_H

#include "sdk.h"

/* a mark's work (0xC bytes, its task header before it) */
typedef struct Mark {
    Uint8 state;                    /* +0x00: 0 at make; 1 waits for the stage's float (+0x40) to pass 650; 2 swings; else ends */
    Uint8 flag;                     /* +0x01: 0 while the swing counts up, 1 while it counts down (toggled at each end) */
    Uint8 pad_02[2];
    Sint32 angle;                   /* +0x04: its turn (njRotateY in its draw); the swing's count is added to it each frame */
    Sint32 counter;                 /* +0x08: the swing: up to 128 and down to -128, one step every eighth frame */
} Mark;

void mark_draw(void *work);         /* 8C0CCFE4 */
void mark_update(void *work);       /* 8C0CD0D4 */
void mark_make(void);               /* 8C0CD168 */

#endif

/* boss_start.c: starts a boss side: its task (list 3, work 0x2C, update FUN_8c0b10e4) with two random flags, then the
   side itself (boss_side_make, which takes the same argument) */
#include "sdk.h"
#include "task.h"
#include "boss_start.h"

extern Uint32 rand16(void);                     /* 8C079530 */
extern void FUN_8c0b10e4(void *work);           /* 8C0B10E4: the task's update (outside this file) */
extern void boss_side_make(Sint32 kind);        /* 8C0AD5C4 */

/* 8C0B1D20: the task's work is cleared, its flags at +0x18 and +0x14 are random bits, and the side is made */
void boss_side_start(Sint32 kind)
{
    Uint8 *w = task_create(FUN_8c0b10e4, 0, 0x2C, 3);

    if (w != 0) {
        w[0] = 0;
        *(Sint32 *)(w + 4) = 0;
        *(Sint16 *)(w + 0x28) = 0;
        *(Sint16 *)(w + 0x1A) = 0;
        w[0x18] = rand16() & 1;
        w[0x1C] = 0;
        w[0x14] = rand16() & 1;
        *(Float *)(w + 0x24) = 0.0f;
    }
    boss_side_make(kind);
}

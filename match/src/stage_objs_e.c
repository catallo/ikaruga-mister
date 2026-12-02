/* stage_objs_e.c: the stage's objects set e: five made by FUN_8c0d0484 (the bank 0x14000000), then its timer (timer_make, 780
   frames). */
#include "sdk.h"
#include "stage_timer.h"
#include "stage_objs_e.h"

extern void FUN_8c0d0484(Float f, Uint32 a, Uint32 b, Uint16 c, Uint16 d);     /* 8C0D0484: makes an object */

/* 8C0CD1E0: makes set e: objects 0x50107 (at 0), 0x50108 and 0x50109 (at 28), 0x5010A and 0x5010B (at 24), each 220 wide;
   then the timer with 0x30C frames */
void stage_objs_e(void)
{
    FUN_8c0d0484(0.0f, 0x14000000, 0x50107, 220, 0);
    FUN_8c0d0484(28.0f, 0x14000000, 0x50108, 220, 250);
    FUN_8c0d0484(28.0f, 0x14000000, 0x50109, 220, 250);
    FUN_8c0d0484(24.0f, 0x14000000, 0x5010A, 220, 500);
    FUN_8c0d0484(24.0f, 0x14000000, 0x5010B, 220, 500);
    timer_make(0x30C);
}

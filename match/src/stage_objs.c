/* stage_objs.c: two sets of three objects the stage makes at its points, each by FUN_8c0d0484 (a float, the bank 0x24000000,
   the object's number and two halfwords). Set a is objects 0x50004 to 0x50006; set b is 0x50007 to 0x50009. */
#include "sdk.h"

extern void FUN_8c0d0484(Float f, Uint32 a, Uint32 b, Uint16 c, Uint16 d);     /* 8C0D0484: makes an object */

/* 8C0C509C: makes set a: the first at 0 and the other two at 12, 0xC3 and 0x2D */
void stage_objs_a(void)
{
    FUN_8c0d0484(0.0f, 0x24000000, 0x50004, 0xF0, 0);
    FUN_8c0d0484(12.0f, 0x24000000, 0x50005, 0xC3, 0x2D);
    FUN_8c0d0484(12.0f, 0x24000000, 0x50006, 0xC3, 0x2D);
}

/* 8C0C510C: makes set b: the first at 0 and the other two at 40, 0xC3 and 0x2D */
void stage_objs_b(void)
{
    FUN_8c0d0484(0.0f, 0x24000000, 0x50007, 0xF0, 0);
    FUN_8c0d0484(40.0f, 0x24000000, 0x50008, 0xC3, 0x2D);
    FUN_8c0d0484(40.0f, 0x24000000, 0x50009, 0xC3, 0x2D);
}

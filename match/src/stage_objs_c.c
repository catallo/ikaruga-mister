/* stage_objs_c.c: the stage's two other sets of objects, each made by FUN_8c0d0484 (a float, the bank 0x24000000, the
   object's number and two halfwords; stage_objs.c has the sets a and b). */
#include "sdk.h"
#include "stage_objs_c.h"

extern void FUN_8c0d0484(Float f, Uint32 a, Uint32 b, Uint16 c, Uint16 d);     /* 8C0D0484: makes an object */

/* 8C0CA1DC: makes set c: seven objects 0x50100 to 0x50106, the first two at 28, the next two at 68, the fifth at 0, the
   last two at 64 */
void stage_objs_c(void)
{
    FUN_8c0d0484(28.0f, 0x24000000, 0x50100, 300, 0);
    FUN_8c0d0484(28.0f, 0x24000000, 0x50101, 300, 0);
    FUN_8c0d0484(68.0f, 0x24000000, 0x50102, 255, 45);
    FUN_8c0d0484(68.0f, 0x24000000, 0x50103, 255, 45);
    FUN_8c0d0484(0.0f, 0x24000000, 0x50104, 210, 90);
    FUN_8c0d0484(64.0f, 0x24000000, 0x50105, 175, 125);
    FUN_8c0d0484(64.0f, 0x24000000, 0x50106, 175, 125);
}

/* 8C0CA2F0: makes set d: two objects 0x5000A and 0x5000B, both at 32 */
void stage_objs_d(void)
{
    FUN_8c0d0484(32.0f, 0x24000000, 0x5000A, 300, 0);
    FUN_8c0d0484(32.0f, 0x24000000, 0x5000B, 300, 0);
}

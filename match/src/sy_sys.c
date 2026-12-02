/* sy_sys.c: the system library's fiber start, callback start and end, file system start and end, the blank wait
   with the border colour, and the mount check (Sega's sg_syfb, syCallback, syfs and vmsapi). Routines of the
   system's start-up that touch the hardware are here too, as they are small. The interrupt mask is raised while
   the callback table is read, as Sega's code does. */
#include "sy_sys.h"

/* 8C029C96: starts the fiber system for the main thread: the fibers' work area and count (syFbrInit), the interrupt
   stack (syFbrSetIntStack), and the thread as the first fiber (syFbrConvertThreadToFiber). Returns 0 if any failed. */
SYFBR syFbrInitEx(Void *work, Sint32 max_fiber, Void *int_stack, Void *data)
{
    Sint32 r;

    r = syFbrInit(work, max_fiber);
    if (r == -1) return 0;
    r = syFbrSetIntStack(int_stack);
    if (r == -1) return 0;
    return syFbrConvertThreadToFiber(data);
}

/* 8C029CE0: the fiber system's end does nothing and returns 1 */
Sint32 syFbrExit(Void)
{
    return 1;
}

/* 8C02A526: waits for the vertical blank, then sets the border colour (Kamui) */
void syWaitVBlankBorder(Sint32 colour)
{
    kmyWaitVBlank(colour);
    kmSetBorderColor(0, 0, 0, 0, colour);
}

/* 8C02B664: sets the register at 0xA05F811C to 0xFF (a 32-bit write), then calls FUN_8c073668, and FUN_8c071252 as its
   last step (the game jumps to it; here it is a call and a return) */
void sy_hw_ff_and_stop(void)
{
    *(volatile Uint32 *)0xA05F811C = 0xFF;
    FUN_8c073668();
    FUN_8c071252();
}

/* 8C02C00C: the callback system's start: the interrupt mask is raised and then put back as it was. The game's
   routine also returns the status register it restored, which no caller reads. */
void syCallbackInit(void)
{
    Sint32 old;

    old = get_imask();
    set_imask(15);
    set_imask(old);
}

/* 8C02C092: the callback system's end: each handler in use (byte 13 is 1) with its priority byte above -0xE0 is
   removed (FUN_8c02c504, with its index), in index order */
void syCallbackFinish(void)
{
    Sint32 i;

    for (i = 0; i < 0x100; i++) {
        if (sy_cb_table[i][13] == 1 && (Sint32)sy_cb_table[i][12] > -0xE0) {
            FUN_8c02c504(i);
        }
    }
}

/* 8C02C7B0: the file system's start: cvFsInit, then the disc's device added (gdCiGetInterface) as the default */
void syFsInit(void)
{
    cvFsInit();
    cvFsAddDev(sy_fs_dev, (void *)gdCiGetInterface, 0);
    cvFsSetDefDev(sy_fs_dev);
}

/* 8C02C7CA: the file system's end (the game jumps to cvFsFinish) */
void syFsFinish(void)
{
    cvFsFinish();
}

/* 8C065D48: checks that a unit is mounted: vmsfs_ismount's result is the routine's */
Sint32 buIsReady(Sint32 unit)
{
    return vmsfs_ismount(unit);
}

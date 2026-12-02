/* sd_b_start.c: the sound library's start-up, which the game calls before it loads the sound driver (FUN_8c05ec34, a
   name of Ghidra's: Sega's is not known). When the library is not started yet, it is started (sdSysInit, with its
   three arguments), and the vertical blank server is added to the interrupt chain at priority 0x900; the handler's
   number is kept in the state (+0xC84). The version string's length is taken and dropped. 0xD000002 when the library is
   already started. Runs with interrupts masked. */
#include "sd_b_start.h"

extern Sint32 strlen();

/* 8C05EC34 */
Sint32 FUN_8c05ec34(void)
{
    Uint32 old;
    Sint32 err = 0;

    old = get_imask();
    set_imask(15);
    if (sd_state == 0) {
        err = sdSysInit(64, 64, 0x200);
        *(Uint32 *)((Uint8 *)sd_state + 0xC84) = syChainAddHandler(0x900, sdSysVsyncServer, 0x60, 0);
        strlen(DAT_8c0d7a60);
    } else {
        err = 0xD000002;
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(FUN_8c05ec34, err);
    return err;
}

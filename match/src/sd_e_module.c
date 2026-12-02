/* sd_e_module.c: the sound library's module ports (Sega's sg_sd2): the check of a module's handle, and its close. A
   module handle is open while its word at +0x6C is 1. The errors go to the library's trap (sdSysErrTrap). */
#include "sd_e_module.h"

/* 8C061544: checks a module's handle: HANDLE_NULL for a null handle, HANDLE_ILLEGAL_VALUE for -1 or a handle not open.
   The error goes to the trap, with this routine's address. */
SDE_ERR sdModuleCheckPort(void *handle)
{
    SDE_ERR err = 0;

    if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (handle == (void *)-1 || *(Sint32 *)((Uint8 *)handle + 0x6C) != 1) {
        err = SDE_ERR_HANDLE_ILLEGAL_VALUE;
    }
    if (err) sdSysErrTrap((void *)0x8C061544, err);
    return err;
}

/* 8C0615C8: opens a module of a kind (IDMI, SHOT or PSTM): the first record of its pool (8, 64 or 16 records of 0x70
   bytes, from the state's table at +0xE0, +0x460 and +0x2060) that is not open is taken: its fields cleared, its
   +0x6C set to 1, its +0x68 to 1, and its address put into *handle. A full pool gives HANDLE_NO_ENOUGH (and *handle 0);
   another kind gives UNKNOW_NUM. The state's first word is the table's base. The error goes to the trap. */
SDE_ERR sdModuleOpen(void **handle, Uint32 kind)
{
    SDE_ERR err = 0;
    Uint8 *base = *(Uint8 **)sd_state;
    Uint8 *rec = 0;
    Sint32 off = 0, n = 0, used = 0;

    if (kind == 0x4944494D) {                   /* 'IDMI' */
        off = 0xE0;
        n = 8;
    } else if (kind == 0x544F4853) {            /* 'SHOT' */
        off = 0x460;
        n = 64;
    } else if (kind == 0x4D545350) {            /* 'PSTM' */
        off = 0x2060;
        n = 16;
    } else {
        err = SDE_ERR_UNKNOW_NUM;
    }
    if (err == 0) {
        Uint8 *p = base + off;

        while (used < n && *(Sint32 *)(p + 0x6C) == 1) {
            used++;
            p += 0x70;
        }
        if (used < n) rec = p;
        if (rec == 0) {
            err = SDE_ERR_HANDLE_NO_ENOUGH;
            *handle = 0;
        } else {
            *(Sint32 *)(rec + 0x6C) = 1;
            *(Sint32 *)(rec + 0x04) = 0;
            *(Sint32 *)(rec + 0x08) = 0;
            *(Sint32 *)(rec + 0x20) = 0;
            *(Sint32 *)(rec + 0x1C) = 0;
            *(Sint32 *)(rec + 0x0C) = 0;
            *(Sint32 *)(rec + 0x14) = 0;
            *(Sint32 *)(rec + 0x18) = 0;
            *(Sint32 *)(rec + 0x24) = 0;
            *(Sint32 *)(rec + 0x28) = 0;
            *(Sint32 *)(rec + 0x40) = 0;
            *(Sint32 *)(rec + 0x3C) = 0;
            *(Sint32 *)(rec + 0x2C) = 0;
            *(Sint32 *)(rec + 0x34) = 0;
            *(Sint32 *)(rec + 0x38) = 0;
            *(Sint32 *)(rec + 0x44) = 0;
            *(Sint32 *)(rec + 0x48) = 0;
            *(Sint32 *)(rec + 0x60) = 0;
            *(Sint32 *)(rec + 0x5C) = 0;
            *(Sint32 *)(rec + 0x4C) = 0;
            *(Sint32 *)(rec + 0x54) = 0;
            *(Sint32 *)(rec + 0x58) = 0;
            *(Sint32 *)(rec + 0x68) = 1;
            *handle = rec;
        }
    }
    if (err) sdSysErrTrap((void *)0x8C0615C8, err);
    return err;
}

/* 8C06158C: closes a module's handle (its +0x6C set to 0) when the check passes; otherwise the error goes to the trap
   (the check has reported it already, so it is reported twice, as the game does) */
SDE_ERR sdModuleClose(void *handle)
{
    SDE_ERR err = sdModuleCheckPort(handle);

    if (err == 0) {
        *(Sint32 *)((Uint8 *)handle + 0x6C) = 0;
    } else {
        sdSysErrTrap((void *)0x8C06158C, err);
    }
    return err;
}

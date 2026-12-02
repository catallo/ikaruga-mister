/* sd_b_drv.c: the sound library's set routines for the sound driver's ports (Sega's sg_sd2): each checks the library is
   started and the handle is given, builds its command in sd_b_cmd_buf (the command word, the port's handle byte, then
   the value: a pan or volume biased by 0x80, a pitch biased by 0x8000) and queues it with FUN_8c05eb6c. The PSTM routines
   do it for each of the port's slots the slot argument picks (-1: all of them). */
#include "sd_b_drv.h"

/* 8C12E364: the ten commands, 20 bytes each (the game's buffers are in its own bss, not the state) */
SdHostCmd sd_b_cmd_buf[10];

/* 8C05E13C: the MIDI sequence's speed (command 7): the handle byte, and the speed as 4 times it with 0x8000 added */
Sint32 sdDrvMidiSeqSetSpeed(Uint8 *p, Sint16 speed)
{
    SdHostCmd *c = &sd_b_cmd_buf[0];
    Sint32 v, err;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (p == 0) {
        err = 0x7000103;
    } else {
        v = speed * 4 + 0x8000;
        c->id = 7;
        c->arg[0] = *p;
        c->arg[2] = (Uint8)v;
        c->arg[3] = (Uint8)(v >> 8);
        err = FUN_8c05eb6c(c);
    }
    if (err != 0) sdSysErrTrap(sdDrvMidiSeqSetSpeed, err);
    return err;
}

/* 8C05E1C4: the MIDI port's pan (command 6): the handle byte, and the pan biased by 0x80 */
Sint32 sdDrvMidiSetPan(Uint8 *p, Sint8 pan)
{
    SdHostCmd *c = &sd_b_cmd_buf[1];
    Sint32 err;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (p == 0) {
        err = 0x7000103;
    } else {
        c->id = 6;
        c->arg[0] = *p;
        c->arg[1] = (Uint8)(pan + 0x80);
        err = FUN_8c05eb6c(c);
    }
    if (err != 0) sdSysErrTrap(sdDrvMidiSetPan, err);
    return err;
}

/* 8C05E23C: the MIDI port's pitch (command 8): the handle byte, and the pitch biased by 0x8000 */
Sint32 sdDrvMidiSetPitch(Uint8 *p, Sint16 pitch)
{
    SdHostCmd *c = &sd_b_cmd_buf[2];
    Sint32 v, err;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (p == 0) {
        err = 0x7000103;
    } else {
        c->id = 8;
        c->arg[0] = *p;
        v = pitch + 0x8000;
        c->arg[2] = (Uint8)v;
        c->arg[3] = (Uint8)(v >> 8);
        err = FUN_8c05eb6c(c);
    }
    if (err != 0) sdSysErrTrap(sdDrvMidiSetPitch, err);
    return err;
}

/* 8C05E2C0: the MIDI port's volume (command 5): the handle byte, and the volume biased by 0x80 */
Sint32 sdDrvMidiSetVol(Uint8 *p, Sint8 vol)
{
    SdHostCmd *c = &sd_b_cmd_buf[3];
    Sint32 err;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (p == 0) {
        err = 0x7000103;
    } else {
        c->id = 5;
        c->arg[0] = *p;
        c->arg[1] = (Uint8)(vol + 0x80);
        err = FUN_8c05eb6c(c);
    }
    if (err != 0) sdSysErrTrap(sdDrvMidiSetVol, err);
    return err;
}

/* 8C05E338: the PSTM port's pan (command 0x26) for each of its slots the slot picks (all for -1): the slot's number in
   the library, and the pan biased by 0x80. The error is the last command's. */
Sint32 sdDrvPstmSetPan(Sint8 *h, Sint8 slot, Sint8 pan)
{
    SdHostCmd *c = &sd_b_cmd_buf[4];
    SdPort *port;
    Sint32 i, err = 0;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else {
        port = SD_B_PORTS + *h;
        for (i = 0; i < port->num; i++) {
            if (slot == i || slot == -1) {
                c->id = 0x26;
                c->arg[0] = port->slot[i];
                c->arg[1] = (Uint8)(pan + 0x80);
                err = FUN_8c05eb6c(c);
            }
        }
    }
    if (err != 0) sdSysErrTrap(sdPstmSetPan, err);
    return err;
}

/* 8C05E3F8: the PSTM port's pitch (command 0x28) for each of its slots the slot picks: the slot's number, and the pitch
   biased by 0x8000. A pitch outside -0x18FF to 0x18FF is 0x3000001; the first failing command stops the loop. */
Sint32 sdDrvPstmSetPitch(Sint8 *h, Sint8 slot, Sint16 pitch)
{
    SdHostCmd *c = &sd_b_cmd_buf[5];
    SdPort *port;
    Sint32 i, v, err = 0;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else if (pitch < -0x18FF || 0x18FF < pitch) {
        err = 0x3000001;
    } else {
        port = SD_B_PORTS + *h;
        v = pitch + 0x8000;
        for (i = 0; i < port->num; i++) {
            if (slot == i || slot == -1) {
                c->id = 0x28;
                c->arg[0] = port->slot[i];
                c->arg[2] = (Uint8)v;
                c->arg[3] = (Uint8)(v >> 8);
                err = FUN_8c05eb6c(c);
                if (err != 0) break;
            }
        }
    }
    if (err != 0) sdSysErrTrap(sdPstmSetPitch, err);
    return err;
}

/* 8C05E4E8: the PSTM port's volume (command 0x25) for each of its slots the slot picks: the slot's number, and the
   volume biased by 0x80. The error is the last command's. */
Sint32 sdDrvPstmSetVol(Sint8 *h, Sint8 slot, Sint8 vol)
{
    SdHostCmd *c = &sd_b_cmd_buf[6];
    SdPort *port;
    Sint32 i, err = 0;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else {
        port = SD_B_PORTS + *h;
        for (i = 0; i < port->num; i++) {
            if (slot == i || slot == -1) {
                c->id = 0x25;
                c->arg[0] = port->slot[i];
                c->arg[1] = (Uint8)(vol + 0x80);
                err = FUN_8c05eb6c(c);
            }
        }
    }
    if (err != 0) sdSysErrTrap(sdPstmSetVol, err);
    return err;
}

/* 8C05E5A8: the one-shot port's pan (command 0x16): the handle byte, and the pan biased by 0x80 */
Sint32 sdDrvShotSetPan(Uint8 *p, Sint8 pan)
{
    SdHostCmd *c = &sd_b_cmd_buf[7];
    Sint32 err;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (p == 0) {
        err = 0x7000103;
    } else {
        c->id = 0x16;
        c->arg[0] = *p;
        c->arg[1] = (Uint8)(pan + 0x80);
        err = FUN_8c05eb6c(c);
    }
    if (err != 0) sdSysErrTrap(sdDrvShotSetPan, err);
    return err;
}

/* 8C05E620: the one-shot port's pitch (command 0x18): the handle byte, and the pitch biased by 0x8000 */
Sint32 sdDrvShotSetPitch(Uint8 *p, Sint16 pitch)
{
    SdHostCmd *c = &sd_b_cmd_buf[8];
    Sint32 v, err;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (p == 0) {
        err = 0x7000103;
    } else {
        c->id = 0x18;
        c->arg[0] = *p;
        v = pitch + 0x8000;
        c->arg[2] = (Uint8)v;
        c->arg[3] = (Uint8)(v >> 8);
        err = FUN_8c05eb6c(c);
    }
    if (err != 0) sdSysErrTrap(sdDrvShotSetPitch, err);
    return err;
}

/* 8C05E6A4: the one-shot port's volume (command 0x15): the handle byte, and the volume biased by 0x80 */
Sint32 sdDrvShotSetVol(Uint8 *p, Sint8 vol)
{
    SdHostCmd *c = &sd_b_cmd_buf[9];
    Sint32 err;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (p == 0) {
        err = 0x7000103;
    } else {
        c->id = 0x15;
        c->arg[0] = *p;
        c->arg[1] = (Uint8)(vol + 0x80);
        err = FUN_8c05eb6c(c);
    }
    if (err != 0) sdSysErrTrap(sdDrvShotSetVol, err);
    return err;
}

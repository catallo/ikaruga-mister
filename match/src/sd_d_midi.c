/* sd_d_midi.c: the sound library's MIDI port routines (Sega's sg_sd2): opening and closing a port, its status and
   its parameters (read from the slot table), and the host commands that reset or continue it. Each routine checks the
   library's state, the handle and its pointers, and reports a failure through sdSysErrTrap. */
#include "sd_d_midi.h"

/* 8C05FFBE: a jump to the library's routine at the address its literal gives (the target is not yet checked) */

/* 8C05FFE4: closes one port: its sequence stopped, its parameters reset, its module closed; the interrupt mask is
   raised while it works (Sega's code does so) */
Sint32 sdMidiClose(SDMIDI handle)
{
    Sint32 err;
    unsigned int old;

    old = get_imask();
    set_imask(15);
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else {
        err = sdMidiSeqStop(handle);
        if (err == 0) {
            err = sdMidiResetPrm(handle);
            if (err == 0) err = sdModuleClose(handle);
        }
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdMidiClose, err);
    return err;
}

/* 8C060088: closes every open port (the eight port blocks in the state), stopping at the first error; the interrupt
   mask is raised while it works */
Sint32 sdMidiCloseAll(void)
{
    Sint32 err = 0;
    Uint32 o;
    SdMidiState *st;
    unsigned int old;

    old = get_imask();
    set_imask(15);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        st = (SdMidiState *)sd_state;
        o = 0;
        do {
            SdMidiPort *p = (SdMidiPort *)(st->ports + 0xE0 + o);

            if (p->open == 1) {
                err = sdMidiClose(p);
                if (err != 0) break;
            }
            o += 0x70;
        } while (o != 0x380);     /* o runs 0, 0x70 ... 0x310 and then 0x380 exactly (the game's test is <) */
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdMidiCloseAll, err);
    return err;
}

/* 8C060140: the port's direct level (read from the slot table, a byte less 0x80) into *out */
Sint32 sdMidiGetDrctLev(SDMIDI handle, Sint8 *out)
{
    Sint32 err = 0;
    Uint8 buf[4];
    SdMidiState *st;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else if (out == 0) {
        err = 0x7000203;
    } else {
        st = (SdMidiState *)sd_state;
        FUN_8c0640ec(st->slots + (Sint32)handle->slot * 0x40 + 0xB, buf);
        *out = (Sint8)(buf[0] - 0x80);
    }
    /* Sega's routine traps under the name of sdMidiGetStat (its caller's), not its own */
    if (err != 0) sdSysErrTrap(sdMidiGetStat, err);
    return err;
}

/* 8C0601C4: the port's error word: the slot's halfword at +2, with bit 9 set when bit 1 was, and bit 1 cleared, when
   the state flags say so (the state byte at +0xAC is 2, the byte at +0xAD at most 80, the byte at +0xAE at most 1) */
Sint32 sdMidiGetErr(SDMIDI handle, Uint32 *err)
{
    Sint32 e = 0;
    Uint16 v[2];
    Uint32 u;
    SdMidiState *st;

    if (sd_state == 0) {
        e = 0xD000001;
    } else if (handle == 0) {
        e = 0x7000103;
    } else if ((Uint32)handle == 0xFFFFFFFFu) {
        e = 0x7000102;
    } else if (err == 0) {
        e = 0x7000203;
    } else if ((Uint32)err == 0xFFFFFFFFu) {
        e = 0x7000202;
    } else {
        st = (SdMidiState *)sd_state;
        *err = 0;
        FUN_8c064128(st->slots + (Sint32)handle->slot * 0x40 + 2, v);
        *err = v[0];
        if (st->ac == 2 && st->ad <= 80 && st->ae <= 1) {
            u = *err;
            *err = u & 0xFFFFFDFFu;
            if (u & 2) *err |= 0x200;
        }
        *err &= 0xFFFFFFFDu;
    }
    if (e != 0) sdSysErrTrap(sdMidiGetErr, e);
    return e;
}

/* 8C0602C8: the port's flags: the slot's first byte, then bits 0x04, 0x10, 0x08 and 0x20 set or cleared by the
   port's own fields (+0x44, +0x48, +0x60, +0x5C) */
Sint32 sdMidiGetFlg(SDMIDI handle, Uint32 *flags)
{
    Sint32 err = 0;
    Uint8 buf[4];
    SdMidiState *st;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else if (flags == 0) {
        err = 0x7000203;
    } else {
        st = (SdMidiState *)sd_state;
        FUN_8c0641c0(st->slots + (Sint32)handle->slot * 0x40, buf);
        *flags = buf[0];
        if (handle->f44 == 0) *flags &= 0xFFFFFFFBu; else *flags |= 4;
        if (handle->f48 == 0) *flags &= 0xFFFFFFEFu; else *flags |= 0x10;
        if (handle->f60 == 0) *flags &= 0xFFFFFFF7u; else *flags |= 8;
        if (handle->f5c == 0) *flags &= 0xFFFFFFDFu; else *flags |= 0x20;
    }
    if (err != 0) sdSysErrTrap(sdMidiGetFlg, err);
    return err;
}

/* 8C0603AC: the port's effect input level (the slot's byte at +9, less 0x80) into *out */
Sint32 sdMidiGetFxInLev(SDMIDI handle, Sint8 *out)
{
    Sint32 err = 0;
    Uint8 buf[4];
    SdMidiState *st;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else if (out == 0) {
        err = 0x7000203;
    } else {
        st = (SdMidiState *)sd_state;
        FUN_8c0640ec(st->slots + (Sint32)handle->slot * 0x40 + 9, buf);
        *out = (Sint8)(buf[0] - 0x80);
    }
    if (err != 0) sdSysErrTrap(sdMidiGetFxInLev, err);
    return err;
}

/* 8C060430: the port's pan (the slot's byte at +6, less 0x80) into *out */
Sint32 sdMidiGetPan(SDMIDI handle, Sint8 *out)
{
    Sint32 err = 0;
    Uint8 buf[4];
    SdMidiState *st;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else if (out == 0) {
        err = 0x7000203;
    } else {
        st = (SdMidiState *)sd_state;
        FUN_8c0640ec(st->slots + (Sint32)handle->slot * 0x40 + 6, buf);
        *out = (Sint8)(buf[0] - 0x80);
    }
    if (err != 0) sdSysErrTrap(sdMidiGetPan, err);
    return err;
}

/* 8C0604B4: the port's pitch (the slot's halfword at +0x10, less 0x8000) into *out; returns 0 whatever the error */
Sint32 sdMidiGetPitch(SDMIDI handle, Sint16 *out)
{
    Sint32 err = 0;
    Uint16 buf[2];
    SdMidiState *st;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else if (out == 0) {
        err = 0x7000203;
    } else {
        st = (SdMidiState *)sd_state;
        FUN_8c06409c(st->slots + (Sint32)handle->slot * 0x40 + 0x10, buf);
        *out = (Sint16)(buf[0] - 0x8000);
    }
    if (err != 0) sdSysErrTrap(sdMidiGetPitch, err);
    return 0;
}

/* 8C06053C: the port's status block: its first halfword 0, then each field from its own routine (the error at +20,
   the flags at +24, the volume at +2, the pan at +3, the pitch at +6, the speed at +8, the effect level at +4, the
   direct level at +5, the sequence address at +16, the total beat time at +12) */
Sint32 sdMidiGetStat(SDMIDI handle, Uint16 *stat)
{
    Sint32 err = 0;
    Uint8 *s;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else if (stat == 0) {
        err = 0x7000203;
    } else {
        s = (Uint8 *)stat;
        *stat = 0;
        sdMidiGetErr(handle, (Uint32 *)(s + 20));
        sdMidiGetFlg(handle, (Uint32 *)(s + 24));
        sdMidiGetVol(handle, (Sint8 *)(s + 2));
        sdMidiGetPan(handle, (Sint8 *)(s + 3));
        sdMidiGetPitch(handle, (Sint16 *)(s + 6));
        sdMidiSeqGetSpeed(handle, s + 8);
        sdMidiGetFxInLev(handle, (Sint8 *)(s + 4));
        sdMidiGetDrctLev(handle, (Sint8 *)(s + 5));
        sdMidiSeqGetCurAdr(handle, s + 16);
        sdMidiSeqGetTotalBeatTime(handle, s + 12);
    }
    if (err != 0) sdSysErrTrap(sdMidiGetStat, err);
    return err;
}

/* 8C06062C: the port's volume (the slot's byte at +4, less 0x80) into *out */
Sint32 sdMidiGetVol(SDMIDI handle, Sint8 *out)
{
    Sint32 err = 0;
    Uint8 buf[4];
    SdMidiState *st;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else if (out == 0) {
        err = 0x7000203;
    } else {
        st = (SdMidiState *)sd_state;
        FUN_8c0640ec(st->slots + (Sint32)handle->slot * 0x40 + 4, buf);
        *out = (Sint8)(buf[0] - 0x80);
    }
    if (err != 0) sdSysErrTrap(sdMidiGetVol, err);
    return err;
}

/* 8C0606B0: opens a port: the module opened with the tag 'MIDI' (0x4944494D), its handle written where handle
   points; the interrupt mask is raised meanwhile */
Sint32 sdMidiOpen(SDMIDI *handle)
{
    Sint32 err;
    unsigned int old;

    old = get_imask();
    set_imask(15);
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else {
        err = sdModuleOpen(handle, 0x4944494Du);
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdMidiOpen, err);
    return err;
}

/* 8C060734: resets a port's parameters: the host command (0xE, the port's slot) is queued, and then the port's
   defaults are put in its block, when the queue took it */
Sint32 sdMidiResetPrm(SDMIDI handle)
{
    Sint32 err = 0;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else {
        sd_midi_cmd_reset.id = 0xE;
        sd_midi_cmd_reset.slot = handle->slot;
        err = FUN_8c05eb6c(&sd_midi_cmd_reset);
        if (err == 0) sdMidiPrmDefault(handle);
    }
    if (err != 0) sdSysErrTrap(sdMidiResetPrm, err);
    return err;
}

/* 8C0607AC: the port's block gets the default parameters: the 32 bytes at sd_midi_prm_def, copied to +4, +36 and +68
   (the copy is the library's quick move, here a plain byte loop) */
Sint32 sdMidiPrmDefault(SDMIDI handle)
{
    Sint32 err = 0;
    Sint32 k, i;
    Uint8 *d;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else {
        for (k = 0; k < 3; k++) {
            d = (Uint8 *)handle + 4 + 32 * k;
            for (i = 0; i < 32; i++) d[i] = sd_midi_prm_def[i];
        }
    }
    if (err != 0) sdSysErrTrap(sdMidiPrmDefault, err);
    return err;
}

/* 8C060820: queues the host command (4, the port's slot) that continues the port's sequence */
Sint32 sdMidiSeqContinue(SDMIDI handle)
{
    Sint32 err = 0;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else {
        sd_midi_cmd_cont.id = 4;
        sd_midi_cmd_cont.slot = handle->slot;
        err = FUN_8c05eb6c(&sd_midi_cmd_cont);
    }
    if (err != 0) sdSysErrTrap(sdMidiSeqContinue, err);
    return err;
}

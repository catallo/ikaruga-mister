/* sd_k_midi_server.c: the sound library's MIDI server (Sega's sg_sd2 sdMidiServer), run once a frame: each open MIDI port
   (its +0x6C flag 1) steps its four ramps: the current value takes the step; a ramp stops at its level when it passes it;
   when the current value's high byte changes, the driver is given the new high byte (the value / 0x100). The library
   must be started (NO_INIT, 0xD000001, otherwise); the error goes to the library's trap. */
#include "sd_k_midi_server.h"

/* 8C060D04: the server. Ports 0 to 7 (0x70 bytes each, from the work area's +0xE0) are looked at in turn */
Sint32 sdMidiServer(void)
{
    Sint32 err = 0;
    Uint8 *work;
    Sint32 i;
    Uint32 old;
    SdMidiServerPort *p;

    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        work = *(Uint8 **)sd_state;
        for (i = 0; i < 0x380; i += 0x70) {
            p = (SdMidiServerPort *)(work + 0xE0 + i);
            if (p->open == 1) {
                /* volume */
                if (p->vol_step != 0) {
                    old = p->vol_cur;
                    p->vol_cur = old + p->vol_step;
                    if (p->vol_step < 0 && p->vol_cur <= p->vol_lev) {
                        p->vol_step = 0;
                        p->vol_cur = p->vol_lev;
                    }
                    if (0 < p->vol_step && p->vol_lev <= p->vol_cur) {
                        p->vol_step = 0;
                        p->vol_cur = p->vol_lev;
                    }
                    if ((old & 0xFFFFFF00) != (p->vol_cur & 0xFFFFFF00)) {
                        sdDrvMidiSetVol((Uint8 *)p, p->vol_cur / 0x100);
                    }
                }
                /* pan */
                if (p->pan_step != 0) {
                    old = p->pan_cur;
                    p->pan_cur = old + p->pan_step;
                    if (p->pan_step < 0 && p->pan_cur <= p->pan_lev) {
                        p->pan_step = 0;
                        p->pan_cur = p->pan_lev;
                    }
                    if (0 < p->pan_step && p->pan_lev <= p->pan_cur) {
                        p->pan_step = 0;
                        p->pan_cur = p->pan_lev;
                    }
                    if ((old & 0xFFFFFF00) != (p->pan_cur & 0xFFFFFF00)) {
                        sdDrvMidiSetPan((Uint8 *)p, p->pan_cur / 0x100);
                    }
                }
                /* sequence speed */
                if (p->speed_step != 0) {
                    old = p->speed_cur;
                    p->speed_cur = old + p->speed_step;
                    if (p->speed_step < 0 && p->speed_cur <= p->speed_lev) {
                        p->speed_step = 0;
                        p->speed_cur = p->speed_lev;
                    }
                    if (0 < p->speed_step && p->speed_lev <= p->speed_cur) {
                        p->speed_step = 0;
                        p->speed_cur = p->speed_lev;
                    }
                    if ((old & 0xFFFFFF00) != (p->speed_cur & 0xFFFFFF00)) {
                        sdDrvMidiSeqSetSpeed((Uint8 *)p, p->speed_cur / 0x100);
                    }
                }
                /* pitch */
                if (p->pitch_step != 0) {
                    old = p->pitch_cur;
                    p->pitch_cur = old + p->pitch_step;
                    if (p->pitch_step < 0 && p->pitch_cur <= p->pitch_lev) {
                        p->pitch_step = 0;
                        p->pitch_cur = p->pitch_lev;
                    }
                    if (0 < p->pitch_step && p->pitch_lev <= p->pitch_cur) {
                        p->pitch_step = 0;
                        p->pitch_cur = p->pitch_lev;
                    }
                    if ((old & 0xFFFFFF00) != (p->pitch_cur & 0xFFFFFF00)) {
                        sdDrvMidiSetPitch((Uint8 *)p, p->pitch_cur / 0x100);
                    }
                }
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C060D04, err);
    return err;
}

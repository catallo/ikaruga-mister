/* sd_e_midi_par.c: a MIDI port's volume and pan, each with a fade (Sega's sdMidiSetVol and sdMidiSetPan). The level
   is set as a signed byte << 8; with a fade time the current level is moved towards it by sdUtilCalculationFade (its
   step is kept beside the level), and the driver gets the current level's high byte. A negative fade time is a
   PRM_OVER_RANGE error (nothing sent). The errors go to the library's trap. */
#include "sd_e_midi_par.h"

extern SDE_ERR sdDrvMidiSetPan(SDMIDI handle, Sint32 pan);
extern SDE_ERR sdDrvMidiSetVol(SDMIDI handle, Sint32 vol);
extern SDE_ERR sdDrvMidiSeqSetSpeed(SDMIDI handle, Sint32 speed);

/* 8C060B70: the sequence's speed with a fade, as the volume (the level, a halfword << 8, at +0x20; the current at +0x40,
   the step at +0x60); the driver gets the current level's high byte. NO_INIT, HANDLE_NULL, PRM_OVER_RANGE as above */
SDE_ERR sdMidiSeqSetSpeed(SDMIDI handle, const Sint16 speed, const Sint32 fade_time)
{
    SDE_ERR err = 0;
    Sint32 cur;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        *(Sint32 *)((Uint8 *)handle + 0x20) = (Sint32)speed << 8;
        if (fade_time == 0) {
            *(Sint32 *)((Uint8 *)handle + 0x40) = *(Sint32 *)((Uint8 *)handle + 0x20);
            *(Sint32 *)((Uint8 *)handle + 0x60) = 0;
        } else if (fade_time < 0) {
            err = SDE_ERR_PRM_OVER_RANGE;
        } else {
            sdUtilCalculationFade(*(Sint32 *)((Uint8 *)handle + 0x40), *(Sint32 *)((Uint8 *)handle + 0x20), fade_time,
                                  (Sint32 *)((Uint8 *)handle + 0x60));
            if (*(Sint32 *)((Uint8 *)handle + 0x60) == 0) {
                *(Sint32 *)((Uint8 *)handle + 0x40) = *(Sint32 *)((Uint8 *)handle + 0x20);
            } else {
                *(Sint32 *)((Uint8 *)handle + 0x40) = *(Sint32 *)((Uint8 *)handle + 0x40) + *(Sint32 *)((Uint8 *)handle + 0x60);
            }
        }
        if (err == 0) {
            cur = *(Sint32 *)((Uint8 *)handle + 0x40);
            if (cur < 0) cur += 0xFF;
            err = sdDrvMidiSeqSetSpeed(handle, cur >> 8);
        }
    }
    if (err) sdSysErrTrap((void *)0x8C060B70, err);
    return err;
}

/* 8C060FB4: the port's pan: NO_INIT, HANDLE_NULL, PRM_OVER_RANGE as above; the pan is stored at +8 (<< 8) and, with no fade,
   the current pan (+0x28) is the same and its step (+0x48) zero */
SDE_ERR sdMidiSetPan(SDMIDI handle, const Sint8 pan, const Sint32 fade_time)
{
    SDE_ERR err = 0;
    Sint32 cur;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        *(Sint32 *)((Uint8 *)handle + 0x08) = (Sint32)pan << 8;
        if (fade_time == 0) {
            *(Sint32 *)((Uint8 *)handle + 0x28) = *(Sint32 *)((Uint8 *)handle + 0x08);
            *(Sint32 *)((Uint8 *)handle + 0x48) = 0;
        } else if (fade_time < 0) {
            err = SDE_ERR_PRM_OVER_RANGE;
        } else {
            sdUtilCalculationFade(*(Sint32 *)((Uint8 *)handle + 0x28), *(Sint32 *)((Uint8 *)handle + 0x08), fade_time,
                                  (Sint32 *)((Uint8 *)handle + 0x48));
            if (*(Sint32 *)((Uint8 *)handle + 0x48) == 0) {
                *(Sint32 *)((Uint8 *)handle + 0x28) = *(Sint32 *)((Uint8 *)handle + 0x08);
            } else {
                *(Sint32 *)((Uint8 *)handle + 0x28) = *(Sint32 *)((Uint8 *)handle + 0x28) + *(Sint32 *)((Uint8 *)handle + 0x48);
            }
        }
        if (err == 0) {
            cur = *(Sint32 *)((Uint8 *)handle + 0x28);
            if (cur < 0) cur += 0xFF;
            err = sdDrvMidiSetPan(handle, cur >> 8);
        }
    }
    if (err) sdSysErrTrap((void *)0x8C060FB4, err);
    return err;
}

/* 8C0610CC: the port's volume, as the pan (the level at +4, the current at +0x24, the step at +0x44) */
SDE_ERR sdMidiSetVol(SDMIDI handle, const Sint8 vol, const Sint32 fade_time)
{
    SDE_ERR err = 0;
    Sint32 cur;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        *(Sint32 *)((Uint8 *)handle + 0x04) = (Sint32)vol << 8;
        if (fade_time == 0) {
            *(Sint32 *)((Uint8 *)handle + 0x24) = *(Sint32 *)((Uint8 *)handle + 0x04);
            *(Sint32 *)((Uint8 *)handle + 0x44) = 0;
        } else if (fade_time < 0) {
            err = SDE_ERR_PRM_OVER_RANGE;
        } else {
            sdUtilCalculationFade(*(Sint32 *)((Uint8 *)handle + 0x24), *(Sint32 *)((Uint8 *)handle + 0x04), fade_time,
                                  (Sint32 *)((Uint8 *)handle + 0x44));
            if (*(Sint32 *)((Uint8 *)handle + 0x44) == 0) {
                *(Sint32 *)((Uint8 *)handle + 0x24) = *(Sint32 *)((Uint8 *)handle + 0x04);
            } else {
                *(Sint32 *)((Uint8 *)handle + 0x24) = *(Sint32 *)((Uint8 *)handle + 0x24) + *(Sint32 *)((Uint8 *)handle + 0x44);
            }
        }
        if (err == 0) {
            cur = *(Sint32 *)((Uint8 *)handle + 0x24);
            if (cur < 0) cur += 0xFF;
            err = sdDrvMidiSetVol(handle, cur >> 8);
        }
    }
    if (err) sdSysErrTrap((void *)0x8C0610CC, err);
    return err;
}

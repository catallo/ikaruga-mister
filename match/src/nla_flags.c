/* nla_flags.c: the NAOMI library's system flags: nlaGetSystemFlag (the record the game reads), the check that puts
   a bad one back to the defaults, the set-up by hand, the EEPROM's five bytes both ways, and the boot ROM's release
   check (its flag is set by the board check, 8C072854, which is not here: it reads the NAOMI board's registers) */
#pragma enumsalwaysint on
#include "sdk.h"
#include "nla_flags.h"

/* 8C07284E nlaGetSystemFlag: the system flags (the game keeps this pointer in credit_conf: its SoundFlag is +4) */
NLA_SYSTEM_FLAG *nlaGetSystemFlag(void)
{
    return &DAT_8c13bd80;
}

/* 8C072576 nla_sysflag_check: a sound or monitor setting out of range is put back to the defaults (Japan, sound on,
   horizontal monitor, 31K display); returns how many were out of range */
Sint32 nla_sysflag_check(NLA_SYSTEM_FLAG *flag)
{
    Sint32 bad = 0;

    if (flag->SoundFlag >= NLA_ADVSND_MAX)
        bad++;
    if (flag->MonitorType >= NLA_MONITOR_TYPE_MAX)
        bad++;
    if (bad) {
        flag->Country = NLA_COUNTRY_JAPAN;
        flag->SoundFlag = NLA_ADVSND_ON;
        flag->MonitorType = NLA_MONITOR_HORIZONTAL;
        flag->DisplayMode = NLA_DISPLAY_31K;
    }
    return bad;
}

/* 8C072692 nla_sysflag_unpack: the flags from the EEPROM's bytes: the sound and the monitor in the first (high and
   low nibble), the game ID in the next four; the country given, the display mode from DIP switch bit 0; checked */
Sint32 nla_sysflag_unpack(const Uint8 *src, NLA_SYSTEM_FLAG *flag, Sint32 country)
{
    flag->Country = country;
    flag->DisplayMode = 1;
    if ((DAT_8c13bd7c & 1) == 0)
        flag->DisplayMode = 0;
    flag->SoundFlag = (src[0] >> 4) & 15;
    flag->MonitorType = src[0] & 15;
    flag->GameID[0] = src[1];
    flag->GameID[1] = src[2];
    flag->GameID[2] = src[3];
    flag->GameID[3] = src[4];
    return nla_sysflag_check(flag);
}

/* 8C0726EC nla_sysflag_pack: the flags as the EEPROM keeps them (the inverse of nla_sysflag_unpack) */
void nla_sysflag_pack(const NLA_SYSTEM_FLAG *flag, Uint8 *dst)
{
    dst[0] = (Uint8)(flag->SoundFlag * 16 + flag->MonitorType);
    dst[1] = flag->GameID[0];
    dst[2] = flag->GameID[1];
    dst[3] = flag->GameID[2];
    dst[4] = flag->GameID[3];
}

/* 8C072802 nlaSetSystemFlagForce: sets the flags by hand; the record is written only when they are right; 0 then,
   else how many were out of range */
Sint32 nlaSetSystemFlagForce(Sint32 country, Sint32 soundflag, Sint32 monitor, Sint32 display)
{
    NLA_SYSTEM_FLAG flag;
    Sint32 bad;

    flag.Country = country;
    flag.SoundFlag = soundflag;
    flag.MonitorType = monitor;
    flag.DisplayMode = display;
    bad = nla_sysflag_check(&flag);
    if (bad != 0)
        return bad;
    DAT_8c13bd80.Country = country;
    DAT_8c13bd80.SoundFlag = soundflag;
    DAT_8c13bd80.MonitorType = monitor;
    DAT_8c13bd80.DisplayMode = display;
    return 0;
}

/* 8C072892 nlaCheckReleaseBootROM: 1 when the boot ROM is the release one (the board check's flag) */
int nlaCheckReleaseBootROM(void)
{
    return DAT_8c13bd78;
}

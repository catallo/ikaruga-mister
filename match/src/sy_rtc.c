/* sy_rtc.c: the real-time clock (Sega's sg_syRtc): its start and end, the read of a date from the clock, and a date
   as a count of seconds. The clock's state is three words in the library's bss, set by the start and the end. */
#include "sy_rtc.h"

Sint32 rtc_dev;             /* 8C119CA0 */
Sint32 rtc_status;          /* 8C119CA4 */
Sint32 rtc_chain;           /* 8C119CA8 */

/* 8C029E64: starts the clock: its unit (FUN_8c02a228), the status cleared, the server run once, then chained as the
   handler of type 0x900 with argument 0x5C. Returns 0. */
Sint32 syRtcInit(void)
{
    rtc_dev = FUN_8c02a228();
    rtc_status = 0;
    syRtcExecServer();
    rtc_chain = syChainAddHandler(0x900, (void *)syRtcExecServer, 0x5C, 0);
    return 0;
}

/* 8C029E8E: forgets the unit and removes the chained handler (the game jumps to FUN_8c02c504) */
void syRtcFinish(void)
{
    rtc_dev = 0;
    FUN_8c02c504(rtc_chain);
}

/* 8C029EC6: reads the date. When the status's bit 0 is set the unit is opened again first and kept; then the clock's
   value is read into date, and the day of the week (FUN_8c02a384, from the year, month and day) and the age of the
   moon (FUN_8c02a3e0) are set. Returns the status. */
Sint32 syRtcGetDate(SYS_RTC_DATE *date)
{
    Sint32 unit;

    if ((rtc_status & 1) == 1) {
        unit = FUN_8c02a228();
        FUN_8c02a050(unit, date);
        rtc_dev = unit;
    } else {
        FUN_8c02a050(rtc_dev, date);
    }
    date->dayofweek = (Uint8)FUN_8c02a384((Sint16)date->year, (Sint8)date->month, (Sint8)date->day);
    date->ageofmoon = (Uint8)FUN_8c02a3e0(date);
    return rtc_status;
}

/* 8C029FBC: the date as a count of seconds: the years since 1948 (1948 is the first leap year in the count; every
   fourth year counted from it) and 365 days a year, less the one leap day of January and February of a leap year,
   plus the days before the month and the day, then hours, minutes and seconds. */
void syRtcDateToCount(const SYS_RTC_DATE *date, Uint32 *count)
{
    Uint32 y;
    Sint32 days;

    y = (Uint32)date->year - 0x79C;
    days = (Sint32)(y >> 2) + ((Sint32)date->year - 0x79E) * 0x16D;
    if ((y & 3) == 0 && date->month < 3) {
        days -= 1;
    }
    days += rtc_days_before[date->month - 1] + (date->day - 1);
    *count = ((((days * 24 + date->hour) * 60 + date->minute) * 60) + date->second);
}

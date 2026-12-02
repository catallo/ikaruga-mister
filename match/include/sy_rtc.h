/* sy_rtc.h: the real-time clock routines of Sega's Shinobi (sg_syRtc: match/src/sy_rtc.c, tests in
   match/tests/sy_rtc.py). A date is SYS_RTC_DATE (the SDK's sg_syrtc.h): year (16 bits), month, day, hour,
   minute, second, day of the week and age of the moon, one byte each. */
#ifndef SY_RTC_H
#define SY_RTC_H

#include "sdk.h"

extern Sint32 rtc_dev;              /* 8C119CA0: the clock's unit (what FUN_8c02a228 gave) */
extern Sint32 rtc_status;           /* 8C119CA4: bit 0 set: the next read opens the unit again; also syRtcGetDate's result */
extern Sint32 rtc_chain;            /* 8C119CA8: the handler syRtcExecServer is chained under */
extern Sint32 rtc_days_before[12];  /* 8C0D6AE8: the days in the year before each month (0, 31, 59, ...) */

/* 8C029E64: starts the clock: its unit, the status cleared, the server run once, then chained as a handler */
Sint32 syRtcInit(void);
/* 8C029E8E: stops the clock: its unit forgotten, the chained handler removed */
void syRtcFinish(void);
/* 8C029EC6: reads the date into date: the unit's clock (reopened first when the status says so), then the day of the
   week and the age of the moon. Returns the status. */
Sint32 syRtcGetDate(SYS_RTC_DATE *date);
/* 8C029FBC: a date as a count of seconds from 1948 (the year's leap days counted from 1948 in every fourth year) */
void syRtcDateToCount(const SYS_RTC_DATE *date, Uint32 *count);

/* the routines of the clock these call (declared here, not in sdk.h) */
Sint32 FUN_8c02a228(void);          /* 8C02A228: opens the clock's unit, retrying (FUN_8c02a2b4); -1 when it cannot */
void FUN_8c02a050(Sint32 unit, SYS_RTC_DATE *date);                  /* 8C02A050: reads the clock into date */
Sint32 FUN_8c02a384(Sint32 year, Sint32 month, Sint32 day);          /* 8C02A384: the day of the week */
Sint32 FUN_8c02a3e0(SYS_RTC_DATE *date);                             /* 8C02A3E0: the age of the moon */
void syRtcExecServer(void);         /* 8C029E9C: the clock's server (run at start and as a handler) */
Sint32 syChainAddHandler(Sint32 type, void *handler, Sint32 arg, Sint32 unk);   /* 8C02C14C */
Sint32 FUN_8c02c504(Sint32 id);     /* 8C02C504: removes a callback handler (the callback system's) */

#endif

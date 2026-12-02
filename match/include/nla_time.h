/* nla_time.h: the NAOMI library's total time (match/src/nla_time.c) */
#ifndef NLA_TIME_H
#define NLA_TIME_H

#include "sdk.h"

#define NLA_TIMER_HI 0xA0710000u        /* the board's timer: the high 16 bits of its count */
#define NLA_TIMER_LO 0xA0710004u        /* the low 16 bits (the word's upper half is not used) */

extern Uint32 *nla_time_ptr;            /* 8C13BAFC: the total time record: [0] the total, [1] the time kept before */
extern Uint32 nla_time_origin;          /* 8C13CA5C: the timer's count when the time started */

void nlaUpdateTotalTime(void);          /* 8C0734CE */

#endif

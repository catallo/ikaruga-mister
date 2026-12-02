/* nla_time.c: the NAOMI library's total time: the board's clock (the AICA's real-time clock, through port_aica.h's macros) (a 32-bit count split over two 16-bit registers)
   less the count at the start, plus the time already kept, is the total time the game reads. Called every 16
   frames by the vertical blank (nlb_vblank.c, when no JAMMA node is busy). */
#include "nla_time.h"
#include "port_aica.h"

/* 8C0734CE nlaUpdateTotalTime: the total time is the timer's count since the start, plus the time kept before it
   (record[1]), into record[0] */
void nlaUpdateTotalTime(void)
{
    Uint32 count;

    count = ((AICA_RD32(NLA_TIMER_HI) & 0xFFFF) << 16) | (AICA_RD32(NLA_TIMER_LO) & 0xFFFF);
    nla_time_ptr[0] = count - nla_time_origin + nla_time_ptr[1];
}

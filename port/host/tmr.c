/* tmr.c: Shinobi's timer (syTmr*, 8C02A578-8C02A602 in the program). On the NAOMI syTmrInit runs the SH-4's TMU0 at
   P-phi/64 (TCR0 = 2; P-phi is 50 MHz: 781,250 counts a second, 1.28 us each), counting down from 0xFFFFFFFF, and
   syTmrGetCount returns 0xFFFFFFFF - TCNT0, a count that goes up. Here the count comes from the host's monotonic
   clock at the same rate; the conversions are the original's integer arithmetic exactly. */
#include <stdint.h>
#include <time.h>

static uint64_t t0_ns;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}

/* 8C02A578: the timer started (its count from 0) */
void syTmrInit(void) { t0_ns = now_ns(); }

/* 8C02A5A2 */
void syTmrFinish(void) {}

/* 8C02A5A6: the count since syTmrInit, at 781,250 a second (wrapping at 2^32, as the TMU's) */
void ika_vblank_if_due(uint64_t now_ns);
uint32_t syTmrGetCount(void)
{
    uint64_t t = now_ns();
    if (t0_ns == 0) t0_ns = t;
    ika_vblank_if_due(t);                       /* a wait on the timer sees the vertical blank's interrupt */
    return (uint32_t)((t - t0_ns) * 781250u / 1000000000u);
}

/* 8C02A5B0: b - a */
uint32_t syTmrDiffCount(uint32_t a, uint32_t b) { return b - a; }

/* 8C02A5B6: counts to microseconds, 1.28 each: (c / 100) * 128 + (c % 100) * 128 / 100 */
uint32_t syTmrCountToMicro(uint32_t c) { return (c / 100u) * 128u + ((c % 100u) * 128u) / 100u; }

/* 8C02A5EA: microseconds to counts: (us >> 7) * 100 + ((us & 127) * 100 >> 7) */
uint32_t syTmrMicroToCount(uint32_t us) { return (us >> 7) * 100u + (((us & 127u) * 100u) >> 7); }

/* prof.h: CvS2's zone timers, none here (aica.c and arm7.c count their work through these) */
#ifndef PROF_H
#define PROF_H
#define PZ_SND_ARM 0
#define PZ_SND_FIQ 0
#define PZ_SND_IO 0
#define PZ_SND_CHANNELS 0
#define PROF_NOW() 0u
#define PROF_START(v) ((void)0)
#define PROF_STOP(zone, v) ((void)0)
#define PROF_ADD(zone, ticks) ((void)0)
#define PROF_COUNT(zone, n) ((void)0)
#endif

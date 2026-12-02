/* snd_drv_stub.c: CvS2's snd_drv.c runs its game's sound driver as C; it is CvS2's own, not needed here. aica.c asks
   it at each FIQ and for the main loop: 0 and -1 leave both to the ARM7 interpreter (exact). */
#include "snd_drv.h"
void snd_drv_set(int mode) { (void)mode; }
int snd_drv_fiq(void) { return 0; }
int snd_drv_main(int cycles, int rate) { (void)cycles; (void)rate; return -1; }
void snd_drv_quiet(int on) { (void)on; }

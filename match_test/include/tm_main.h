/* tm_main.h: the test program's start and end, its static initialisers, the interrupt mask and the sound driver's
   start (match_test/src/tm_main.c) */
#ifndef TM_MAIN_H
#define TM_MAIN_H

void tm_init(void);                     /* 8C04D528 */
int tm_irq_mask(unsigned int level);    /* 8C04D624 */
void tm_exit(void);                     /* 8C04D644 */
void tm_static_init(void);              /* 8C04D6A8 */
void tm_static_fini(void);              /* 8C04D6EC */
void tm_snd_init(void);                 /* 8C04DB18 */

#endif

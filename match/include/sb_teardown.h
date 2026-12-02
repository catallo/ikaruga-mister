/* sb_teardown.h: the run-time's chains of routines, for the program's start and end (match/src/sb_teardown.c) */
#ifndef SB_TEARDOWN_H
#define SB_TEARDOWN_H

#include "sdk.h"

/* a destructor registered as a global: the chain's links, the routine, and its argument */
typedef struct sb_dtor {
    struct sb_dtor *next;
    void (*func)(void *arg, Sint32 which);
    void *arg;
} SB_DTOR;

extern SB_DTOR *sb_dtor_chain;                  /* 8C14B5A4: the registered destructors, the last first */
extern void (*sb_static_init_table[])(void);    /* 8C117208: the static initialisers' routines (none here) */

void sb_destroy_global_chain(void);             /* 8C078010 (CodeWarrior's ___destroy_global_chain) */
void sb_static_initializers(void);              /* 8C078040 */

#endif

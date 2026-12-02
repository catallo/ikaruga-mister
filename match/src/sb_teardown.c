/* sb_teardown.c: the run-time's chains of routines to call at the start and at the end of the program
   (CodeWarrior's staticinitialize and the global destructor chain): the static initialisers' table, which is
   empty in this program (its start and end are one address), and the destructors registered as globals are
   called, last registered first, when the program ends (sb_destructors, sbinit.c). */
#include "sb_teardown.h"

/* 8C078010 sb_destroy_global_chain (CodeWarrior's ___destroy_global_chain, named without its underscores: the test loader skips those): each registered destructor is taken off the chain (the head is set to its
   next first), then called with its argument and -1 (the object is being destroyed, not built) */
void sb_destroy_global_chain(void)
{
    SB_DTOR *d;

    while (sb_dtor_chain != 0) {
        d = sb_dtor_chain;
        sb_dtor_chain = d->next;
        d->func(d->arg, -1);
    }
}

/* 8C078040 sb_static_initializers: CodeWarrior's __call_static_initializers: each routine of the static initialisers'
   table is called in turn, from its start to its end. Both are the same address in this program (no initialisers),
   so the table is never walked */
void sb_static_initializers(void)
{
    void (**p)(void);
    void (**end)(void);

    for (p = sb_static_init_table, end = sb_static_init_table; p != end; p++)
        (*p)();
}

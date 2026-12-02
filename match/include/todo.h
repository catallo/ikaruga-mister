/* todo.h: routines and variables the C refers to that are not worked out yet, under Ghidra's names (FUN_, DAT_
   and LAB_ with the address), which tools/matchcheck.py takes as their addresses. Each moves to its own header,
   with a real name and prototype, when its turn comes. Prototypes here are only what the callers show. */
#ifndef TODO_H
#define TODO_H

#include "sdk.h"

void FUN_8c07ccd4(void);
void FUN_8c07f640(const char *dir, Sint32 a, void *b);
void FUN_8c07afb0(Sint32 a);
void fog_eor(void);
extern Sint32 DAT_8c0ddf00[];
extern Sint32 DAT_8c175098;
extern Uint8 DAT_8c175414;

#endif

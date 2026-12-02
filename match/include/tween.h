/* tween.h: tasks that take a variable of the game from its value to another over some frames, eased by a
   cosine (match/src/tween.c). The stage scripts and the enemies' events start them (12 callers of the integer
   one, 10 of the float one). */
#ifndef TWEEN_H
#define TWEEN_H

#include "sdk.h"

typedef struct Tween {              /* the work of both kinds, 0x18 bytes (list 5) */
    Uint8 flags;                    /* 0x80: the lock is cleared when the task is removed, not when it ends */
    Uint8 state;                    /* 0 starting, 1 running */
    Sint16 phase;                   /* 0 to 0x8000 (an angle): past it, the end */
    Sint16 step;                    /* 0x8000 / frames */
    Sint16 unk_06;
    union { Sint32 i; Float f; } from;  /* the variable's value when it began */
    union { Sint32 i; Float f; } to;
    Uint8 *lock;                    /* 0 or a byte that is 1 while it runs: a tween waits for it to be 0 */
    void *var;                      /* the variable: a Sint32 or a Float */
} Tween;

void tween_int_update(Tween *w);
void tween_int_end(Tween *w);
Tween *tween_int_start(Uint8 flags, Uint8 *lock, Sint32 *var, Sint32 to, Uint32 frames);
void tween_float_update(Tween *w);
void tween_float_end(Tween *w);
Tween *tween_float_start(Float to, Uint8 flags, Uint8 *lock, Float *var, Uint32 frames);

#endif

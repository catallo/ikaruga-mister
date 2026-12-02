/* st_load.h: the stage's ST_OBJ01 bank, and the three stage banks loaded at a stage's start (match/src/st_load.c). */
#ifndef ST_LOAD_H
#define ST_LOAD_H

#include "sdk.h"

Sint32 st_load_obj01(Uint8 async);                      /* 8C0D40E0: the ST_OBJ01 bank (5) by name */
void st_load_all(void);                                 /* 8C0D40F8: ST_BG00, ST_OBJ00 and ST_OBJ01, not async */

#endif

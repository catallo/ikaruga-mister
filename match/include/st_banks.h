/* st_banks.h: two stage banks loaded by name (match/src/st_banks.c): ST_BG00 and ST_OBJ00. */
#ifndef ST_BANKS_H
#define ST_BANKS_H

#include "sdk.h"

Sint32 st_load_bg00(Uint8 async);                       /* 8C0D40B0: the ST_BG00 bank (8) by name */
Sint32 st_load_obj00(Uint8 async);                      /* 8C0D40C8: the ST_OBJ00 bank (4) by name */

#endif

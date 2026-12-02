/* st_banks.c: two stage banks loaded by name (st_banks.h): their names and tables are the game's, the async flag is
   passed on as it came. Called from the game's bank tables (no direct caller in the code). */
#include "sdk.h"
#include "loader.h"
#include "st_banks.h"

extern Uint8 PTR_8c1171a0[];        /* 8C1171A0: the ST_BG00 bank's table (LoadEntry lines) */
extern Uint8 PTR_8c116f14[];        /* 8C116F14: the ST_OBJ00 bank's table */

/* 8C0D40B0: the ST_BG00 bank (8) loaded by name with its table, the async flag as given */
Sint32 st_load_bg00(Uint8 async)
{
    return bank_load_ex(async, "ST_BG00", 8, (LoadEntry *)PTR_8c1171a0);
}

/* 8C0D40C8: the ST_OBJ00 bank (4) loaded by name with its table, the async flag as given */
Sint32 st_load_obj00(Uint8 async)
{
    return bank_load_ex(async, "ST_OBJ00", 4, (LoadEntry *)PTR_8c116f14);
}

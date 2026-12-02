/* st_load.c: the stage's ST_OBJ01 bank (5) loaded by name, and the stage's three banks loaded together at a stage's
   start (st_load.h). Their names and tables are the game's; the async flag is passed on as it came. */
#include "sdk.h"
#include "loader.h"
#include "st_banks.h"
#include "st_load.h"

extern Uint8 PTR_8c116f80[];        /* 8C116F80: the ST_OBJ01 bank's table (LoadEntry lines) */

/* 8C0D40E0: the ST_OBJ01 bank (5) loaded by name with its table, the async flag as given */
Sint32 st_load_obj01(Uint8 async)
{
    return bank_load_ex(async, "ST_OBJ01", 5, (LoadEntry *)PTR_8c116f80);
}

/* 8C0D40F8: the stage's three banks (ST_BG00, ST_OBJ00, ST_OBJ01) loaded in turn, not async */
void st_load_all(void)
{
    st_load_bg00(0);
    st_load_obj00(0);
    st_load_obj01(0);
}

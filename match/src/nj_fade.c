/* nj_fade.c: Ninja's fade: the fog switched on and off for it (njFadeEnable, njFadeDisable), and njExecuteFade, which
   gives Kamui a fog table with every entry at one level (the fade's). */
#include "sdk.h"
#include "nj_3d_fog.h"

/* 8C0575CA: the fog on (njFogMode 0) */
void njFadeEnable(void)
{
    njFogMode(0);
}

/* 8C0575D0: the fog off (njFogMode 0x800000) */
void njFadeDisable(void)
{
    njFogMode(0x800000);
}

/* 8C05760A: the fog table of 128 entries, every one at level f, handed to Kamui (kmSetFogTable) */
void njExecuteFade(Float f)
{
    NJS_FOG_TABLE table;
    Sint32 i;

    for (i = 0; i < 128; i++)
        table[i] = f;
    kmSetFogTable(table);
}

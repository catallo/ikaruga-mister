/* nj_3d_fog.h: Ninja's fog (match/src/nj_3d_fog.c) and the Kamui and Ninja routines it calls. */
#ifndef NJ_3D_FOG_H
#define NJ_3D_FOG_H

#include "sdk.h"

void kmSetFogDensity(Uint32 density);       /* 8C033960: Kamui's fog density */
void kmSetFogTable(NJS_FOG_TABLE fog);      /* 8C0339A0: Kamui's fog table */
void kmSetFogTableColor(Uint32 color);      /* 8C033A20: Kamui's fog table colour */
void njFogMode(Uint32 mode);                /* 8C0555DC: the fog bits (nj_system.c) */

void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f);  /* 8C057650 */
void njSetFogColor(Uint32 c);               /* 8C0575D8 */
void njFogEnable(void);                     /* 8C0575BC */
void njSetFogTable(NJS_FOG_TABLE fog);      /* 8C057632 */

#endif

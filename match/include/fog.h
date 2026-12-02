/* fog.h: the fog and Ninja's whole-screen fade (match/src/fog.c). The stage's code sets fog_mode and fog_on;
   the end-of-render callback then gives Ninja the fog table or the fade's level each frame. */
#ifndef FOG_H
#define FOG_H

#include "sdk.h"

extern NJS_FOG_TABLE fog_table;     /* made by fog_range */
extern Float fog_fade;              /* mode 1: the level given to njExecuteFade */
extern Uint8 fog_mode;              /* 0: the fog table, 1: Ninja's fade */
extern Uint8 fog_on;                /* not 0: the callback sets the fog (or fade) each frame */

void fog_off(void);
void fog_range(Float n, Float f);
void fog_color(Uint8 r, Uint8 g, Uint8 b);
void fog_eor(void);
void fog_fade_set(Float f);

#endif

/* fog.c: the fog and Ninja's whole-screen fade */
#include "sdk.h"
#include "fog.h"

/* 8C07CCD4: no more fog (or fade) from the callback, and Ninja's switched off */
void fog_off(void)
{
    fog_on = 0;
    switch (fog_mode) {
    case 0:
        njFogDisable();
        break;
    case 1:
        njFadeDisable();
        break;
    }
}

/* 8C07CD14: the fog's table for a near and a far distance */
void fog_range(Float n, Float f)
{
    njGenerateFogTable3(fog_table, n, f);
}

/* 8C07CD24: the fog's colour */
void fog_color(Uint8 r, Uint8 g, Uint8 b)
{
    njSetFogColor(0xFF000000 | r << 16 | g << 8 | b);
}

/* 8C07CD48: the end-of-render callback (screen_init gives it to njSetEORCallback) */
void fog_eor(void)
{
    if (fog_on != 0) {
        switch (fog_mode) {
        case 0:
            njSetFogTable(fog_table);
            break;
        case 1:
            njExecuteFade(fog_fade);
            break;
        }
    }
}

/* 8C07CD9C: the fade's level */
void fog_fade_set(Float f)
{
    fog_fade = f;
}

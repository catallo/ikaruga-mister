/* nj_3d_fog.c: Ninja's fog: njGenerateFogTable3 (the fog table of 128 floats for a near and a far distance, and the
   fog density the Kamui takes: the table's step is a power of two times a fraction of 16ths, from frexp), njSetFogColor
   (the fog colour, to the Kamui's table colour), njFogEnable (the fog on: njFogMode 0) and njSetFogTable (the table
   given to the Kamui, at the end of each render). Kamui's routines (km*) are called, not decompiled. */
#include "sdk.h"
#include "nj_3d_fog.h"
#include <mathf.h>

/* 8C057650: the fog table fog (128 floats) for the near distance n and the far one f (n is below 0; f below n). The
   density is set by Kamui first: 0x8010 when n is below -65535, else from frexp of -f: the mantissa's top byte and the
   exponent less 1 (a signed byte). Each entry is one over the step of its 16th (a power of two, from the entry's
   sixteenth), at the far distance over the table's count; when the far value over 256 is above n, the first value is
   -f and the table is turned into the fog's own (each entry 1 - (entry + f) / (the count's entry + f), the entries past
   the count 0). */
void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f)
{
    Float nf = -f;
    Float fv9, dv, val;
    Uint32 density;
    int e;
    Sint32 i, k, cnt = 0;

    if (-65535.0f > n) {
        density = 0x8010;
    } else {
        Float mant = frexpf(nf, &e);
        density = (Uint32)((Sint32)(mant * 65536.0f) & 0xFF00) | (Uint32)(Sint32)(Sint8)(e - 1);
    }
    kmSetFogDensity(density);

    fv9 = (f / 256.0f > n) ? nf : 1.0f;
    for (i = 0; i < 128; i++) {
        dv = ((Float)(1 << (i >> 4)) * ((Float)(i & 15) + 16.0f)) / 16.0f;
        val = fv9 / dv;
        fog[i] = val;
        if (val > -n)
            cnt++;
    }
    if (fv9 == nf) {
        dv = fog[cnt] + f;
        for (k = 0; k < cnt; k++)
            fog[k] = 1.0f - (fog[k] + f) / dv;
        for (k = cnt; k < 128; k++)
            fog[k] = 0.0f;
    }
}

/* 8C0575D8: the fog colour c (the Kamui's table colour) */
void njSetFogColor(Uint32 c)
{
    kmSetFogTableColor(c);
}

/* 8C0575BC: the fog on: the fog mode 0 */
void njFogEnable(void)
{
    njFogMode(0);
}

/* 8C057632: the fog table fog given to the Kamui */
void njSetFogTable(NJS_FOG_TABLE fog)
{
    kmSetFogTable(fog);
}

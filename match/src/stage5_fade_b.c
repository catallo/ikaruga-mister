/* stage5_fade_b.c: the stage 5 fog and light fades the script makes after its start (work/script_st5.txt): the fog faded to
   colour 70, 110, 150, range -100 to -450 over 360 frames (stage5_fog_b; its entry 8C0C2430 is the whole of it here, and the body
   at 8C0C2434 it falls into is run by its test), the light faded to direction 0x8300 and 0x7200 over 300 frames (stage5_light_b),
   and the fog faded to 255, 140, 40, -100, -450 over 2500 frames (stage5_fog_c, whose entry 8C0C2534 sets fr1 and falls into
   8C0C2538: that body is not a routine of its own here). */
#include "sdk.h"
#include "fog_lerp.h"
#include "light.h"

/* 8C0C2430: the fog faded to 70, 110, 150, -100, -450, 0 over 360 frames */
void stage5_fog_b(void)
{
    Float to[6];

    to[0] = 70.0f;
    to[1] = 110.0f;
    to[2] = 150.0f;
    to[3] = -100.0f;
    to[4] = -450.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 360);
}

/* 8C0C2494: the light faded to direction 0x8300 and 0x7200, colours 1, 1, 1, intensity 1, ambient 0.25, multi colours
   (1, 0.74, 0.54), ambient colour (0.4, 0.5, 0.6), over 300 frames */
void stage5_light_b(void)
{
    LightSet lt;

    lt.ax = 0x8300;
    lt.ay = 0x7200;
    lt.r = 1.0f;
    lt.g = 1.0f;
    lt.b = 1.0f;
    lt.inten = 1.0f;
    lt.ambient = 0.25f;
    lt.mr = 1.0f;
    lt.mg = 0.74f;
    lt.mb = 0.54f;
    lt.ar = 0.4f;
    lt.ag = 0.5f;
    lt.ab = 0.6f;
    light_fade_to(&lt, 300);
}

/* 8C0C2534: the fog faded to 255, 140, 40, -100, -450, 0 over 2500 frames (its first value is the one it sets in fr1) */
void stage5_fog_c(void)
{
    Float to[6];

    to[0] = 255.0f;
    to[1] = 140.0f;
    to[2] = 40.0f;
    to[3] = -100.0f;
    to[4] = -450.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 2500);
}

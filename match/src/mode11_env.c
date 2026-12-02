/* mode11_env.c: the light and fog of mode 11 (its stage table 8C115BA4) at its start: the directional light (its angles,
   colours, intensity and ambient levels), the fog's colour, range and fade, kept in the stage's state at 0x108-0x114
   (written here), the fog's mode 0 (the table) and on. */
#include "sdk.h"
#include "light.h"
#include "fog.h"
#include "fog_lerp.h"
#include "mode11_env.h"

/* 8C0D4160: mode 11's light (angles 0xC000, 0; colours 1, intensity 1, ambient 0.25; Multi colours 1, Multi ambient 0.3,
   0.48, 0.5), the fog's colour (128, 180, 205), range -100 to -800 and fade 0.5, its table mode and on */
void mode11_env(void)
{
    light.ax = 0xC000;
    light.ay = 0;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.3f;
    light.ag = 0.48f;
    light.ab = 0.5f;
    FOG_STATE.rgb[0] = 0x80;
    FOG_STATE.rgb[1] = 0xB4;
    FOG_STATE.rgb[2] = 0xCD;
    FOG_STATE.range_near = -100.0f;
    FOG_STATE.range_far = -800.0f;
    FOG_STATE.fade = 0.5f;
    fog_range(FOG_STATE.range_near, FOG_STATE.range_far);
    fog_color(FOG_STATE.rgb[0], FOG_STATE.rgb[1], FOG_STATE.rgb[2]);
    fog_fade_set(FOG_STATE.fade);
    fog_mode = 0;
    fog_on = 1;
}

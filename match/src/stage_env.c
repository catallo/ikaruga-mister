/* stage_env.c: a stage's light and fog. stage_env_1 and stage_env_2 set the directional light (its angles, its
   colours and intensity, the ambient levels), the fog's range (fog_range) and its colour (fog_color, from the
   stage's state at 0x108-0x10A, which it is read back from), the fog's mode 0 (the table) and on. stage_light_warm
   sets the light's colour only. */
#include "sdk.h"
#include "light.h"
#include "fog.h"
#include "stage_env.h"

extern Uint8 stage_state_q[];           /* 8C1E7D24: the stage's state (script.h's); its fog colour at 0x108 */

/* 8C094754: stage 1's light (angles 0xF380, 0xC000; colours 1, 0.5, 0.25 and so on) and fog (range -2500 to -8000,
   colour 200, 145, 100), its table mode and on */
void stage_env_1(void)
{
    light.ax = 0xF380;
    light.ay = 0xC000;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.25f;
    light.ag = 0.25f;
    light.ab = 0.25f;
    stage_state_q[0x108] = 200;
    stage_state_q[0x109] = 0x91;
    stage_state_q[0x10A] = 100;
    *(Float *)&stage_state_q[0x10C] = -2500.0f;
    *(Float *)&stage_state_q[0x110] = -8000.0f;
    *(Float *)&stage_state_q[0x114] = 0.5f;
    fog_range(*(Float *)&stage_state_q[0x10C], *(Float *)&stage_state_q[0x110]);
    fog_color(stage_state_q[0x108], stage_state_q[0x109], stage_state_q[0x10A]);
    fog_mode = 0;
    fog_on = 1;
}

/* 8C094878: the light's colour 0.8, 0.56, 0.4 */
void stage_light_warm(void)
{
    light.r = 0.8f;
    light.g = 0.56f;
    light.b = 0.4f;
}

/* 8C0948A8: the second stage's light (angles 0xC000, 0; colours 1, ambient colour 0.5, 0.4, 0.3) and fog (range
   -3000 to -10000, colour 120, 120, 120), its table mode and on */
void stage_env_2(void)
{
    light.ax = 0xC000;
    light.ay = 0;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.ar = 0.5f;
    light.ag = 0.4f;
    light.ab = 0.3f;
    stage_state_q[0x108] = 120;
    stage_state_q[0x109] = 120;
    stage_state_q[0x10A] = 120;
    *(Float *)&stage_state_q[0x10C] = -3000.0f;
    *(Float *)&stage_state_q[0x110] = -10000.0f;
    fog_range(*(Float *)&stage_state_q[0x10C], *(Float *)&stage_state_q[0x110]);
    fog_color(stage_state_q[0x108], stage_state_q[0x109], stage_state_q[0x10A]);
    fog_mode = 0;
    fog_on = 1;
}

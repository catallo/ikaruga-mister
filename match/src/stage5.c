/* stage5.c: stage 5's phases, called from its script (work/script_st5.txt): its banks (loaded and freed by name, in
   groups), its start-up light and fog (stage5_init), its wipe, its four objects, its music, the fog faded to new values
   (stage5_fog_a, whose entry sets fr1 and falls into 8C0C2330: that body is not a routine of its own here), and the light
   faded (stage5_light_fade). */
#include "sdk.h"
#include "sound.h"
#include "loader.h"
#include "fog.h"
#include "fog_lerp.h"
#include "light.h"
#include "wipe_fx.h"
#include "script.h"
#include "stage5.h"

extern LoadEntry PTR_8c1147c8[];        /* 8C1147C8: OBJ00's table */
extern LoadEntry PTR_8c114874[];        /* 8C114874: OBJ01's table */
extern LoadEntry PTR_8c114998[];        /* 8C114998: OBJ02's table */
extern LoadEntry PTR_8c114a28[];        /* 8C114A28: OBJ03's table */
extern LoadEntry PTR_8c114a98[];        /* 8C114A98: BG00's table */
extern LoadEntry PTR_8c114b18[];        /* 8C114B18: BG01's table */
extern LoadEntry PTR_8c114bdc[];        /* 8C114BDC: BG02's table */
extern void FUN_8c0d0484(Float f, Uint32 a, Uint32 b, Uint16 c, Uint16 d);     /* 8C0D0484: makes an object */

/* 8C0C1FE0: stage 5's OBJ00 bank (2) by name, asynchronously if async */
void stage5_load_obj00(Sint32 async)
{
    bank_load_ex(async, "S05_OBJ00", 2, PTR_8c1147c8);
}

/* 8C0C1FF8: stage 5's OBJ01 bank (3) */
void stage5_load_obj01(Sint32 async)
{
    bank_load_ex(async, "S05_OBJ01", 3, PTR_8c114874);
}

/* 8C0C2010: stage 5's OBJ02 bank (4) */
void stage5_load_obj02(Sint32 async)
{
    bank_load_ex(async, "S05_OBJ02", 4, PTR_8c114998);
}

/* 8C0C2028: stage 5's OBJ03 bank (5) */
void stage5_load_obj03(Sint32 async)
{
    bank_load_ex(async, "S05_OBJ03", 5, PTR_8c114a28);
}

/* 8C0C2040: stage 5's BG00 bank (8) */
void stage5_load_bg00(Sint32 async)
{
    bank_load_ex(async, "S05_BG00", 8, PTR_8c114a98);
}

/* 8C0C2058: stage 5's BG01 bank (9) */
void stage5_load_bg01(Sint32 async)
{
    bank_load_ex(async, "S05_BG01", 9, PTR_8c114b18);
}

/* 8C0C2070: stage 5's BG02 bank (10) */
void stage5_load_bg02(Sint32 async)
{
    bank_load_ex(async, "S05_BG02", 10, PTR_8c114bdc);
}

/* 8C0C2088: the first group of banks, synchronously: BG00 and OBJ00, then BG01 and OBJ01 asynchronously */
void stage5_load_banks_a(void)
{
    stage5_load_bg00(0);
    stage5_load_obj00(0);
    stage5_load_bg01(1);
    stage5_load_obj01(1);
}

/* 8C0C20B8: frees the banks OBJ00 (2) and BG00 (8) */
void stage5_free_banks_a(void)
{
    bank_free(2);
    bank_free(8);
}

/* 8C0C20D0: the second group: BG01 and OBJ01 synchronously, then BG02 and OBJ02 asynchronously */
void stage5_load_banks_b(void)
{
    stage5_load_bg01(0);
    stage5_load_obj01(0);
    stage5_load_bg02(1);
    stage5_load_obj02(1);
}

/* 8C0C2100: frees the banks OBJ01 (3) and BG01 (9) */
void stage5_free_banks_b(void)
{
    bank_free(3);
    bank_free(9);
}

/* 8C0C2118: the third group, synchronously: OBJ02 and BG02 */
void stage5_load_banks_c(void)
{
    stage5_load_obj02(0);
    stage5_load_bg02(0);
}

/* 8C0C2134: the stage's start values: the directional light (direction 0x C000 and 0, colours 1, 1, 1, intensity 1,
   ambient 0.25, multi colours 1, 1, 1, ambient colour 0.5, 0.5, 0.5); the fog from (75, 100, 155) with range -70 to
   -500 and fade 0.5; fog_mode 0 and fog_on 1 */
void stage5_init(void)
{
    light.ax = 0xc000;
    light.ay = 0;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.5f;
    light.ag = 0.5f;
    light.ab = 0.5f;
    FOG_STATE.rgb[0] = 75;
    FOG_STATE.rgb[1] = 100;
    FOG_STATE.rgb[2] = 155;
    FOG_STATE.range_near = -70.0f;
    FOG_STATE.range_far = -500.0f;
    FOG_STATE.fade = 0.5f;
    fog_range(FOG_STATE.range_near, FOG_STATE.range_far);
    fog_color(FOG_STATE.rgb[0], FOG_STATE.rgb[1], FOG_STATE.rgb[2]);
    fog_fade_set(FOG_STATE.fade);
    fog_mode = 0;
    fog_on = 1;
}

/* 8C0C2268: a screen wipe with id 0x80000 */
void stage5_wipe(void)
{
    wipe_create(0x80000);
}

/* 8C0C2278: four objects made by FUN_8c0d0484 (kind 0x24000000, models 0x50000 to 0x50003): the first at (0x118, 0)
   with its float 0, the second at (0xEB, 0x2D) with 0, the third and fourth at (0xBE, 0x5A) with 20 */
void stage5_objs(void)
{
    FUN_8c0d0484(0.0f, 0x24000000, 0x50000, 0x118, 0);
    FUN_8c0d0484(0.0f, 0x24000000, 0x50001, 0xeb, 0x2d);
    FUN_8c0d0484(20.0f, 0x24000000, 0x50002, 0xbe, 0x5a);
    FUN_8c0d0484(20.0f, 0x24000000, 0x50003, 0xbe, 0x5a);
}

/* 8C0C2304: the music: wait for the port (sound 7), then sound 0x106 */
void stage5_music(void)
{
    snd_midi_play_wait(0, 7);
    snd_midi_play(0, 0x106);
}

/* 8C0C232C: the fog faded to colour 70, 110, 150, range -70 to -500, over 360 frames (its first value is the one it sets
   in fr1 and falls into 8C0C2330) */
void stage5_fog_a(void)
{
    Float to[6];

    to[0] = 70.0f;
    to[1] = 110.0f;
    to[2] = 150.0f;
    to[3] = -70.0f;
    to[4] = -500.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 360);
}

/* 8C0C2390: the light faded to direction 0xE400 and 0x6900, colours 1, 1, 1, intensity 1, ambient 0.25, multi colours
   (1, 0.74, 0.54), ambient colour (0.4, 0.5, 0.6), over 300 frames */
void stage5_light_fade(void)
{
    LightSet lt;

    lt.ax = 0xe400;
    lt.ay = 0x6900;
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

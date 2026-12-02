/* stage4.c: stage 4's phases, called from its script (work/script_st4.txt): its three banks (loaded by name), its
   start-up light and fog (stage4_init), the fog faded to new ones over frames (the light too, in b and c), its music,
   its shot sound, its wipe, and the stage's start (mode 9: its sound bank, the screen dark and a fade in of 90 frames,
   its script; the next scene is 10). The fog presets' entries each carry their whole fade; the bodies they fall
   into (8C0B7C6C and the rest) are not written as routines of their own. */
#include "sdk.h"
#include "sound.h"
#include "screen.h"
#include "game.h"
#include "script.h"
#include "loader.h"
#include "fog.h"
#include "fog_lerp.h"
#include "light.h"
#include "wipe_fx.h"
#include "stage4.h"

#define SS_U8(o) (*(Uint8 *)((Uint8 *)&stage_state_q + (o)))    /* a byte of stage_state_q */
#define SS_F(o) (*(Float *)((Uint8 *)&stage_state_q + (o)))     /* a float of stage_state_q */

extern Sint32 stage4_table[];           /* 8C0F3F68: the stage's script */
extern char s_SFX_ST04_BIN[];           /* 8C0F424D: the sound bank file name "SFX_ST04.BIN" */
extern LoadEntry PTR_8c0f717c[];        /* 8C0F717C: BG00's table */
extern LoadEntry PTR_8c0f6f50[];        /* 8C0F6F50: OBJ00's table */
extern LoadEntry PTR_8c0f713c[];        /* 8C0F713C: OBJ01's table */

/* 8C0B7AB4: stage 4's BG00 bank (8) by name, asynchronously if async */
void stage4_load_bg00(Sint32 async)
{
    bank_load_ex(async, "S04_BG00", 8, PTR_8c0f717c);
}

/* 8C0B7ACC: stage 4's OBJ00 bank (2) */
void stage4_load_obj00(Sint32 async)
{
    bank_load_ex(async, "S04_OBJ00", 2, PTR_8c0f6f50);
}

/* 8C0B7AE4: stage 4's OBJ01 bank (3) */
void stage4_load_obj01(Sint32 async)
{
    bank_load_ex(async, "S04_OBJ01", 3, PTR_8c0f713c);
}

/* 8C0B7AFC: the three banks, synchronously */
void stage4_load_all(void)
{
    stage4_load_bg00(0);
    stage4_load_obj00(0);
    stage4_load_obj01(0);
}

/* 8C0B7B24: the stage's start values: the directional light (direction 0, colours 1, 0.8, 0.6, ambient 0.25, the
   multi colours 1, 1, 1, the ambient colour 0.46, 0.44, 0.4); the fog from 60, 30, 0 in colour and range -60 to -900,
   its fade at 0; the fog's own table is set (fog_mode 0, fog_on 1) */
void stage4_init(void)
{
    light.ax = 0;
    light.ay = 0;
    light.r = 1.0f;
    light.g = 0.8f;
    light.b = 0.6f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.46f;
    light.ag = 0.44f;
    light.ab = 0.4f;
    SS_U8(0x108) = 60;
    SS_U8(0x109) = 30;
    SS_U8(0x10A) = 0;
    SS_F(0x10C) = -60.0f;
    SS_F(0x110) = -900.0f;
    SS_F(0x114) = 0.0f;
    fog_range(SS_F(0x10C), SS_F(0x110));
    fog_color(SS_U8(0x108), SS_U8(0x109), SS_U8(0x10A));
    fog_fade_set(SS_F(0x114));
    fog_mode = 0;
    fog_on = 1;
}

/* 8C0B7C68: the fog faded to colour 60, 30, 0, range -60 to -700, over 60 frames (its first value is the one it
   sets in fr0 and falls into 8C0B7C6C) */
void stage4_fog_a(void)
{
    Float to[6];

    to[0] = 60.0f;
    to[1] = 30.0f;
    to[2] = 0.0f;
    to[3] = -60.0f;
    to[4] = -700.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 60);
}

/* 8C0B7CC4: the fog faded to colour 40, 25, 0, range -30 to -220, over 200 frames, and the light faded to angle -0x2000,
   colours (1, 0.8, 0.6), ambient 0.25, multi colours (1, 0.8, 0.6), ambient colour (0.46, 0.44, 0.4), over 200 frames
   (its first value is the one it sets in fr0 and falls into 8C0B7CC8) */
void stage4_fog_b(void)
{
    Float to[6];
    LightSet lt;

    to[0] = 40.0f;
    to[1] = 25.0f;
    to[2] = 0.0f;
    to[3] = -30.0f;
    to[4] = -220.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 200);
    lt.ax = -0x2000;
    lt.ay = 0;
    lt.r = 1.0f;
    lt.g = 0.8f;
    lt.b = 0.6f;
    lt.inten = 1.0f;
    lt.ambient = 0.25f;
    lt.mr = 1.0f;
    lt.mg = 0.8f;
    lt.mb = 0.6f;
    lt.ar = 0.46f;
    lt.ag = 0.44f;
    lt.ab = 0.4f;
    light_fade_to(&lt, 200);
}

/* 8C0B7DB8: the fog faded to colour 60, 30, 0, range -60 to -600, and the light faded to angle 0, colours (1, 0.8, 0.6),
   ambient 0.25, multi colours (1, 0.8, 0.6), ambient colour (0.46, 0.44, 0.4), over 500 frames (its first value is the
   one it sets in fr0 and falls into 8C0B7DBC) */
void stage4_fog_c(void)
{
    Float to[6];
    LightSet lt;

    to[0] = 60.0f;
    to[1] = 30.0f;
    to[2] = 0.0f;
    to[3] = -60.0f;
    to[4] = -600.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 500);
    lt.ax = 0;
    lt.ay = 0;
    lt.r = 1.0f;
    lt.g = 0.8f;
    lt.b = 0.6f;
    lt.inten = 1.0f;
    lt.ambient = 0.25f;
    lt.mr = 1.0f;
    lt.mg = 0.8f;
    lt.mb = 0.6f;
    lt.ar = 0.46f;
    lt.ag = 0.44f;
    lt.ab = 0.4f;
    light_fade_to(&lt, 500);
}

/* 8C0B7EA8: the fog faded to colour 60, 30, 0, range -20 to -170, over 300 frames (its first value is the one it sets
   in fr0 and falls into 8C0B7EAC) */
void stage4_fog_d(void)
{
    Float to[6];

    to[0] = 60.0f;
    to[1] = 30.0f;
    to[2] = 0.0f;
    to[3] = -20.0f;
    to[4] = -170.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 300);
}

/* 8C0B7F08: the fog faded to colour 100, 60, 20, range -60 to -600, over 300 frames (its first value is the one it
   sets in fr0 and falls into 8C0B7F0C) */
void stage4_fog_e(void)
{
    Float to[6];

    to[0] = 100.0f;
    to[1] = 60.0f;
    to[2] = 20.0f;
    to[3] = -60.0f;
    to[4] = -600.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 300);
}

/* 8C0B7F6C: the fog faded to colour 60, 30, 0, range -60 to -600, over 180 frames (its first value is the one it sets
   in fr0 and falls into 8C0B7F70) */
void stage4_fog_f(void)
{
    Float to[6];

    to[0] = 60.0f;
    to[1] = 30.0f;
    to[2] = 0.0f;
    to[3] = -60.0f;
    to[4] = -600.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 180);
}

/* 8C0B7FCC: the music: a wait for the music port (sound 10), then sound 0x10A */
void stage4_music(void)
{
    snd_midi_play_wait(0, 10);
    snd_midi_play(0, 0x10A);
}

/* 8C0B7FF4: the wipe, 8 << 16 */
void stage4_wipe(void)
{
    wipe_create(0x80000);
}

/* 8C0B8004: the music, sound 0x101 */
void stage4_music_101(void)
{
    snd_midi_play(0, 0x101);
}

/* 8C0B8018: the music, sound 0x102 */
void stage4_music_102(void)
{
    snd_midi_play(0, 0x102);
}

/* 8C0B802C: the music, sound 0x100 */
void stage4_music_100(void)
{
    snd_midi_play(0, 0x100);
}

/* 8C0B803C: the shot sound 0x101 */
void stage4_shot_101(void)
{
    snd_shot_play(0, 0x101);
}

/* 8C0B8050: the music, sound 0x103 */
void stage4_music_103(void)
{
    snd_midi_play(0, 0x103);
}

/* 8C0B8064: the boss's music (sound 0x3A) */
void stage4_music_boss(void)
{
    snd_midi_play(0, 0x3A);
}

/* 8C0B8070: the music's volume down to -127 over 0x4000 */
void stage4_music_quiet(void)
{
    snd_midi_vol(0, -127, 0x4000);
}

/* 8C0B8084: mode 9, stage 4 starts: its sound bank (SFX_ST04.BIN), its banks, the start values, a fade in of 90 frames,
   its script; the next scene is 10; the practice flags clear the two bits of DAT_8c174e34 (not in the attract);
   DAT_8c174e50 is cleared */
Sint32 stage4_start(void)
{
    sfx_bank_load_q(s_SFX_ST04_BIN, 1);
    stage4_load_all();
    stage4_init();
    fade_set(0xFF, 0, 0, 0);
    fade_start(0, 0, 0, 0, 90);
    stage_begin_q(stage4_table);
    stage_state_q.next_mode = 10;
    if (g_attract_q == 0) {
        if ((DAT_8c174e4c & 1) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFE;
        }
        if ((DAT_8c174e4c & 2) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFD;
        }
    }
    DAT_8c174e50 = 0;
    return 0;
}

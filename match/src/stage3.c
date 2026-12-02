/* stage3.c: stage 3's phases, called from its script (work/script_st3.txt): the fog and the light faded to new ones
   over frames, its music, its wipe, and the start of the stage (mode 8: its sound bank, the screen dark and a fade in
   of 90 frames, its script; the next scene is 9). */
#include "sdk.h"
#include "fog_lerp.h"
#include "sound.h"
#include "screen.h"
#include "game.h"
#include "script.h"
#include "fog.h"
#include "light.h"
#include "wipe_fx.h"
#include "stage3.h"

extern Sint32 stage3_table[];           /* 8C0EE46C: the stage's script */
extern char s_SFX_ST03_BIN[];           /* 8C0EE6E8: the sound bank file name "SFX_ST03.BIN" */

/* 8C0AC454: the fog faded to colour 80, 120, 160, range -80 to -600, over 360 frames */
void stage3_fog_a(void)
{
    Float to[6];

    to[0] = 80.0f;
    to[1] = 120.0f;
    to[2] = 160.0f;
    to[3] = -80.0f;
    to[4] = -600.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 360);
}

/* 8C0AC4B8: the light faded to angles 0xC000, 0 and the colours (multi 1, 0.7, 0.5; ambient 0.4, 0.44, 0.5) over 300
   frames */
void stage3_light_a(void)
{
    LightSet to;

    to.ax = 0xC000;
    to.ay = 0;
    to.r = 1.0f;
    to.g = 1.0f;
    to.b = 1.0f;
    to.inten = 1.0f;
    to.ambient = 0.25f;
    to.mr = 1.0f;
    to.mg = 0.7f;
    to.mb = 0.5f;
    to.ar = 0.4f;
    to.ag = 0.44f;
    to.ab = 0.5f;
    light_fade_to(&to, 300);
}

/* 8C0AC54C: the fog faded to colour 80, 120, 160, range -80 to -220, over 360 frames (its first value is the one it
   sets in fr1 and falls into 8C0AC550) */
void stage3_fog_b(void)
{
    Float to[6];

    to[0] = 80.0f;
    to[1] = 120.0f;
    to[2] = 160.0f;
    to[3] = -80.0f;
    to[4] = -220.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 360);
}

/* 8C0AC5B0: the light faded to angles 0xA000, 0x2000 and the colours (multi 1, 0.64, 0.4; ambient 0.5, 0.56) over 300
   frames */
void stage3_light_b(void)
{
    LightSet to;

    to.ax = 0xA000;
    to.ay = 0x2000;
    to.r = 1.0f;
    to.g = 1.0f;
    to.b = 1.0f;
    to.inten = 1.0f;
    to.ambient = 0.25f;
    to.mr = 1.0f;
    to.mg = 0.64f;
    to.mb = 0.4f;
    to.ar = 0.4f;
    to.ag = 0.5f;
    to.ab = 0.56f;
    light_fade_to(&to, 300);
}

/* 8C0AC648: the stage's music: a wait for the music port (sound 5), then sound 0x10B */
void stage3_music(void)
{
    snd_midi_play_wait(0, 5);
    snd_midi_play(0, 0x10B);
}

/* 8C0AC670: the music's volume down to -127 over 10000 */
void stage3_music_quiet(void)
{
    snd_midi_vol(0, -127, 10000);
}

/* 8C0AC684: the wipe, 8 << 16 */
void stage3_wipe(void)
{
    wipe_create(0x80000);
}

/* 8C0AC694: the boss's music (sound 0x3A) */
void stage3_music_boss(void)
{
    snd_midi_play(0, 0x3A);
}

/* 8C0AC6A0: mode 8, stage 3: its sound bank (SFX_ST03.BIN), the screen dark (fade_set) and a fade in of 90 frames;
   the next scene is 9; the stage's script begins; the practice flags clear the two bits of DAT_8c174e34 (not in the
   attract); DAT_8c174e50 is cleared */
Sint32 stage3_start(void)
{
    sfx_bank_load_q(s_SFX_ST03_BIN, 1);
    fade_set(0xFF, 0, 0, 0);
    fade_start(0, 0, 0, 0, 90);
    stage_begin_q(stage3_table);
    stage_state_q.next_mode = 9;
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

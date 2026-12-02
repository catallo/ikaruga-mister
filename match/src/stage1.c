/* stage1.c: stage 1's phases: the bank loads and frees its script calls at each point (the banks by name are in
   stage_load.c), its music, and the start of the stage (mode 6: its sound bank, the fades, the stage's script). */
#include "sdk.h"
#include "sound.h"
#include "screen.h"
#include "script.h"
#include "demo.h"
#include "stage_load.h"
#include "loader.h"
#include "stage1.h"

extern char s_SFX_ST01_BIN[];           /* 8C0E1477: the stage's sound bank file name */
extern Sint32 stage1_table[];           /* 8C0E0E34: the stage's script */
extern Uint8 g_attract_q;
extern Uint8 DAT_8c174e4c;              /* the practice flags: bit 0 and 1 clear the two bits of DAT_8c174e34 */
extern Uint8 DAT_8c174e34;
extern Uint8 DAT_8c174e50;              /* cleared at the start */
extern Uint8 DAT_8c0e12d0[];            /* 8C0E12D0: the attract's demonstration header */

/* 8C094AA0: frees bank 3 (OBJ01) */
void stage1_free_obj01(void)
{
    bank_free(3);
}

/* 8C094AAC: the banks OBJ01 (3) and BG01 (5), at once */
void stage1_load_obj01_bg01(void)
{
    stage_load_obj01(0);
    stage_load_bg01(0);
}

/* 8C094AC8: the banks OBJ00 (2), BG02 (6) and BG02B (8), in the background */
void stage1_load_obj00_bg02(void)
{
    stage_load_obj00(1);
    stage_load_bg02(1);
    stage_load_bg02b(1);
}

/* 8C094AF0: frees bank 5 (BG01) */
void stage1_free_bg01(void)
{
    bank_free(5);
}

/* 8C094AFC: OBJ00, BG02 and BG02B at once, then BG03 in the background */
void stage1_load_bg03(void)
{
    stage_load_obj00(0);
    stage_load_bg02(0);
    stage_load_bg02b(0);
    stage_load_bg03(1);
}

/* 8C094B2C: frees bank 2 (OBJ00) and bank 6 (BG02) */
void stage1_free_obj00_bg02(void)
{
    bank_free(2);
    bank_free(6);
}

/* 8C094B44: BG02B and BG03 at once, then the boss bank (3) in the background */
void stage1_load_boss(void)
{
    stage_load_bg02b(0);
    stage_load_bg03(0);
    stage_load_boss(1);
}

/* 8C094B6C: the stage's music (sound 0x3a, not placed) */
void stage1_music(void)
{
    snd_midi_play(0, 0x3a);
}

/* 8C094B78: mode 6, stage 1: its sound bank, the screen dark (fade_set), and a fade in of 90 frames when the
   stage state's byte +0x15 is set; the next scene is 7; the stage's script begins; in the attract the stage's
   demonstration starts, otherwise the practice flags clear the two bits of DAT_8c174e34; the music starts */
Sint32 stage1_start(void)
{
    sfx_bank_load_q(s_SFX_ST01_BIN, 1);
    fade_set(0xFF, 0, 0, 0);
    if (((Uint8 *)&stage_state_q)[0x15] != 0) {
        fade_start(0, 0, 0, 0, 90);
    }
    ((Uint8 *)&stage_state_q)[0x14] = 7;
    stage_begin_q(stage1_table);
    if (g_attract_q == 0) {
        if ((DAT_8c174e4c & 1) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFE;
        }
        if ((DAT_8c174e4c & 2) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFD;
        }
    } else {
        demo_start((DemoHead *)DAT_8c0e12d0);
    }
    DAT_8c174e50 = 0;
    snd_midi_play(0, 0x10F);
    return 0;
}

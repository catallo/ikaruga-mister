/* stage5_begin.c: stage 5's start (mode 10, game.c's mode_start): its sound bank (SFX_ST05.BIN), its objects bank, a fade in of
   90 frames, its script (stage5_table); the next scene is 12; the practice flags clear the two bits of DAT_8c174e34 (not in the
   attract); DAT_8c174e50 is cleared. stage5_sound plays sound 0x3a. */
#include "sdk.h"
#include "sound.h"
#include "screen.h"
#include "game.h"
#include "script.h"
#include "ship_pair_rise.h"
#include "stage5.h"

extern Sint32 stage5_table[];                  /* 8C0F762C: the stage's script */
extern char s_SFX_ST05_BIN[];         /* 8C0F78DF: the sound bank file name "SFX_ST05.BIN" */

/* 8C0C25A4: mode 10, stage 5 starts (see the file's comment); returns 0 */
Sint32 stage5_start(void)
{
    sfx_bank_load_q(s_SFX_ST05_BIN, 1);
    fade_set(0xFF, 0, 0, 0);
    fade_start(0, 0, 0, 0, 90);
    stage5_load_obj03(0);
    stage_begin_q(stage5_table);
    stage_state_q.next_mode = 12;
    if (g_attract_q == 0) {
        if ((play_mode & 1) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFE;
        }
        if ((play_mode & 2) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFD;
        }
    }
    play_players_q = 0;
    return 0;
}

/* 8C0C2598: sound 0x3a (snd_midi_play with no place) */
void stage5_sound(void)
{
    snd_midi_play(0, 0x3a);
}

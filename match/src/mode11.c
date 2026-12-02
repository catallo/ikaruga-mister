/* mode11.c: mode 11 (its stage table 8C115BA4, the sound bank SFX_ST03.BIN): its start (mode11_handler: its sound bank,
   the screen dark and a fade in of 90 frames, its script, the next scene; the demo's header when in the attract), and the
   stage's last two calls from its script: the screen's fade out to black over 90 frames (stage_fade_out) and the sounds
   stopped (stage_snd_stop). */
#include "sdk.h"
#include "sound.h"
#include "script.h"
#include "demo.h"
#include "game.h"
#include "screen.h"
#include "ship_pair_rise.h"
#include "mode11.h"

extern Sint32 mode11_table[];           /* 8C115BA4: the stage's script (stage_begin_q) */
extern char s_SFX_ST03_BIN_11[];          /* 8C1160D6: the sound bank file name "SFX_ST03.BIN" (in the string pool at 8C1160BC) */
extern Uint8 DAT_8c115f98[];            /* 8C115F98: the attract demonstration's header (demo_start) */
extern Sint32 DAT_8c175098;             /* 8C175098: the screen's state, cleared when the stage fades out */

/* 8C0D4480: mode 11 starts: the sound bank SFX_ST03.BIN (1), the screen dark and a fade in of 90 frames, the player
   count 3, the stage's script, the next scene (6, or 4 in the attract), the demo's header (in the attract) and the
   sound 0x10B */
Sint32 mode11_handler(void)
{
    sfx_bank_load_q(s_SFX_ST03_BIN_11, 1);
    fade_set(0xFF, 0, 0, 0);
    fade_start(0, 0, 0, 0, 90);
    play_players_q = 3;
    stage_begin_q(mode11_table);
    if (g_attract_q == 0) {
        stage_state_q.next_mode = 6;
    } else {
        stage_state_q.next_mode = 4;
    }
    demo_start((DemoHead *)DAT_8c115f98);
    snd_midi_play(NULL, 0x10B);
    return 0;
}

/* 8C0D4120: the stage's end: the screen's state cleared, then clear to opaque black over 90 frames (fade_set to clear
   at once, fade_start to 0xFF000000 in all four corners) */
void stage_fade_out(void)
{
    DAT_8c175098 = 0;
    fade_set(0, 0, 0, 0);
    fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
}

/* 8C0D4450: the stage's end sounds: in the attract the one-shot port 7 stops, in a game every sound stops */
void stage_snd_stop(void)
{
    if (g_attract_q == 0) {
        snd_shot_stop(7);
    } else {
        snd_stop_all();
    }
}

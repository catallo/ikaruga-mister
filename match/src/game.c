/* game.c: the game's top level: its set-up, the start of a scene, a frame of a scene's tasks, the pause */
#include "sdk.h"
#include "task.h"
#include "screen.h"
#include "main.h"
#include "game.h"
#include "disc.h"
#include "sound.h"
#include "light.h"

void rand_seed_set(unsigned long seed);
NLA_CREDIT_CONF *FUN_8c07284e(void);            /* Sega's NAOMI library: nlaGetCreditConf */
void FUN_8c073384(int pl, int sequence);        /* NAOMI library: nlaChangeCreditSequence */
void FUN_8c073244(NLA_CREDIT_INFO *info);       /* NAOMI library: nlaGetCreditData */
Sint32 FUN_8c0716be(void);                      /* NAOMI library: 1 when the Maple bus is idle */
void FUN_8c073206(void);                        /* NAOMI library: waits for the Maple bus, then calls 8C070B20 */
void FUN_8c07fb6c(void);
void FUN_8c07fbac(void);
void FUN_8c07fba8(void);
void FUN_8c07f2fc(void);
void FUN_8c07f6bc(Uint32 n);
void FUN_8c080370(Sint32 a);
void FUN_8c0801d4(void);
void FUN_8c0800d8(void);
Sint32 attract_input_q(void);
Sint32 mode01_boot(void), mode02_title(void), mode03_handler(void), mode04_handler(void), mode05_modesel(void);
Sint32 stage1_start(void), stage2_start(void), stage3_start(void), stage4_start(void), stage5_start(void);
Sint32 mode11_handler(void), mode12_handler(void);
extern Uint8 DAT_8c175094;
extern Sint32 DAT_8c175098;
extern Uint8 DAT_8c1e7cc8;                      /* 1: mode_start has the NAOMI library do FUN_8c073206 first */
extern struct { Uint8 unk_00[0x19]; Uint8 unk_19; } DAT_8c1e4044;

/* 8C078CA0: the game's variables as they are at the start, the credits, the two players' buttons, and each
   part's set-up; the first scene is the boot's. Returns 0 */
Sint32 game_init(void)
{
    DAT_8c174e50 = 0;
    DAT_8c174e08 = 0;
    DAT_8c174e54 = 0;
    DAT_8c174e4c = 0;
    DAT_8c174e40 = 0;
    g_attract_q = 1;
    DAT_8c174e44 = 0;
    g_frame_run = 0;
    g_frame = 0;
    pause_sounds = 0;
    DAT_8c174e0c = 0;
    DAT_8c1e7cc8 = 0;
    DAT_8c174e14 = 1;
    DAT_8c174df4[1] = -1;
    DAT_8c174df4[0] = -1;
    DAT_8c174dfc = -1;
    rand_seed_set(0xA6B99CD);
    credit_conf = FUN_8c07284e();
    FUN_8c073384(0, 0);
    FUN_8c073384(1, 0);
    FUN_8c073244(&credit_info);
    DAT_8c174d7c = 0;
    pad1_q[0] = syMalloc(sizeof(Pad));
    syMemSet(pad1_q[0], 0, sizeof(Pad));
    pad1_q[1] = syMalloc(sizeof(Pad));
    syMemSet(pad1_q[1], 0, sizeof(Pad));
    sw_test.on = sw_test.off = sw_test.pressed = sw_test.released = 0;
    sw_service.on = sw_service.off = sw_service.pressed = sw_service.released = 0;
    task_lists_init();
    disc_init();
    screen_init();
    snd_init();
    light_init();
    FUN_8c07fb6c();
    FUN_8c07fbac();
    FUN_8c07fba8();
    g_mode = 1;
    return 0;
}

/* 8C078E48: the game's end (main, after the frame loop). Returns 0 */
Sint32 game_exit(void)
{
    snd_close();
    return 0;
}

/* 8C078E5C: starts a scene: every task removed, the fade, the screen and the sounds as at the start, the pause
   off; then the scene's own routine, which makes its tasks and says what g_mode is to be (0: run them) */
void mode_start(Sint32 (*handler)(void))
{
    Uint32 i;

    while (FUN_8c0716be() == 0)
        ;
    for (i = 0; i < 7; i++)
        task_list_free(i, 0xFF);
    FUN_8c07f2fc();
    fade_reset();
    DAT_8c175094 = 0;
    DAT_8c175098 = 0;
    fade_set(0, 0, 0, 0);
    for (i = 2; i < 16; i++)
        FUN_8c07f6bc(i);
    for (i = 1; i < 4; i++)
        snd_bank_free(i);
    DAT_8c174e34 |= 1;
    DAT_8c174e34 |= 2;
    g_paused_q = 0;
    DAT_8c174e38 = 0;
    pause_end = 0;
    if (DAT_8c1e7cc8 == 1 && DAT_8c1e4044.unk_19 == 1) {
        while (FUN_8c0716be() == 0)
            ;
        FUN_8c073206();
    }
    DAT_8c1e7cc8 = 0;
    g_mode_prev = g_mode;
    g_mode = handler();
}

/* 8C078F70: the pause, each frame. g_paused_q counts down to 1, which is the pause; as it begins the sounds
   are paused, and when pause_end is set they go on and the pause is over (not in scene 11) */
void pause_update(void)
{
    if (g_paused_q != 1) {
        if (g_paused_q != 0) g_paused_q--;
    } else if (pause_end != 0) {
        if (pause_sounds != 0 && g_mode_prev != 11) {
            snd_midi_resume();
            snd_shot_resume();
            pause_sounds = 0;
        }
        g_paused_q = 0;
    } else if (pause_sounds == 0 && g_mode_prev != 11) {
        snd_midi_pause();
        snd_shot_pause();
        pause_sounds = 1;
    }
    pause_end = 0;
}

/* 8C079014: a frame of the scene that is running: its tasks updated (only list 6 during the pause) and drawn */
void game_frame(void)
{
    pause_update();
    if (attract_input_q() == 0) {
        snd_frame();
        njUnitMatrix(0);
        if (U8(g_paused_q) == 1) {
            task_update_list(6);
            njStartDraw();
            light_frame();
            task_draw_list(0);
            task_draw_list(1);
            task_draw_list(2);
            task_draw_list(3);
            task_draw_list(4);
            task_draw_list(5);
            task_draw_list(6);
        } else {
            light_count_reset();
            task_update_list(0);
            task_update_list(1);
            task_update_list(2);
            task_update_list(3);
            task_update_list(4);
            task_update_list(5);
            njStartDraw();
            light_frame();
            task_draw_list(0);
            task_draw_list(1);
            task_draw_list(2);
            task_draw_list(3);
            task_draw_list(4);
            task_draw_list(5);
            g_frame_run++;
        }
        if (U8(DAT_8c174e38) == 0) {
            DAT_8c174df8++;
            DAT_8c174dec[0]++;
            DAT_8c174dec[1]++;
        }
        if (U8(g_attract_q) != 0 && U8(g_mode_prev) != 4) FUN_8c080370(2);
        FUN_8c0801d4();
        fade_draw();
        njRender();
        tex_reload_flush();
        if (U8(sw_test.pressed) != 0) main_quit = 1;
    }
}

/* 8C0791A8: a frame of the game: the running scene's tasks, or the start of the scene g_mode asks for.
   Returns 0 */
Sint32 mode_frame(void)
{
    FUN_8c0800d8();
    switch (U8(g_mode)) {
    case 0: game_frame(); break;
    case 1: mode_start(mode01_boot); break;
    case 2: mode_start(mode02_title); break;
    case 3: mode_start(mode03_handler); break;
    case 4: mode_start(mode04_handler); break;
    case 12: mode_start(mode12_handler); break;
    case 5: mode_start(mode05_modesel); break;
    case 11: mode_start(mode11_handler); break;
    case 6: mode_start(stage1_start); break;
    case 7: mode_start(stage2_start); break;
    case 8: mode_start(stage3_start); break;
    case 9: mode_start(stage4_start); break;
    case 10: mode_start(stage5_start); break;
    }
    g_frame++;
    return 0;
}

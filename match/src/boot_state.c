/* boot_state.c: the game's state set-up and reset that the boot's scenes (the title, the game's start, the
   ranking's end) call: the attract, the players' records and ships, the title's menus and fade, and the
   settings' lines on the title */
#include "sdk.h"
#include "main.h"
#include "game.h"
#include "sprite2d.h"
#include "text.h"
#include "screen.h"
#include "sound.h"
#include "backup.h"
#include "start.h"

#define sprintf sscanf                  /* the C library's sprintf (8C074D0C): see attract.c */

/* the backup's settings by their offsets (backup.h's Backup has the others' names): +0x12 stock, +0x13 difficulty,
   +0x14 extend, +0x15 control, +0x16 the three buttons */
#define BK(off) (*(Uint8 *)((Uint8 *)&backup + (off)))

extern Uint8 play_mode;                 /* 8C174E4C: the players in play (bits 0 and 1) */
extern Uint8 play_players_q;            /* 8C174E50 */
extern Uint8 g_attract_q;               /* 8C174E48 */
extern Uint8 DAT_8c174e1c;              /* the player-stock setting in force (start.h) */
extern Uint8 DAT_8c174e10;              /* the extend setting in force */
extern Uint8 DAT_8c174e20;              /* 1: started from the practice */
extern Uint8 DAT_8c174e54;
extern char DAT_8c0ded4c[];             /* the strings of the file 8C080B04 is in (start.h) */
extern char *DAT_8c0de740[4];           /* EASY, NORMAL, HARD, USER SELECT */
extern char *DAT_8c0de710[4][2];        /* the extend settings' lines */
extern SpritePos DAT_8c0de750[2], DAT_8c0de778[2], DAT_8c0de7a0[2], DAT_8c0de7c8[2];

Sint32 credit_enough(Uint8 p);          /* 8C0801BC (attract.c) */
void player_init(Sint32 pl);
void player_stats_clear(Sint32 p);
void game_reset(void);
void menu_push(void);
void menu_pop(void);

/* 8C080A20: the scene after a game's end: no player in (play_mode 0), the attract on (g_attract_q 1), the
   stage's no_pause flag cleared, and the sound back on when the coin settings say so */
void attract_on(void)
{
    play_mode = 0;
    g_attract_q = 1;
    stage_state_q.no_pause = 0;
    if (*(Sint32 *)((Uint8 *)credit_conf + 4) != 0) snd_mute = 0;
}

/* 8C080A58: the stage's marks reset: stage_state_q's unk_1c (six bytes) to -1 */
void stage_marks_reset(void)
{
    stage_state_q.unk_1c[0] = -1;
    stage_state_q.unk_1c[1] = -1;
    stage_state_q.unk_1c[2] = -1;
    stage_state_q.unk_1c[3] = -1;
    stage_state_q.unk_1c[4] = -1;
    stage_state_q.unk_1c[5] = -1;
}

/* 8C080A74: a player joins: the player's ship set up (player_init), the backup's control and three buttons
   into the stage's, the player the last to join, the credit's count started (8C174DF4 1) and the score's
   counter cleared (8C174DEC 0) */
void player_join(Sint32 pl)
{
    Uint8 p = (Uint8)pl;

    player_init(pl);
    stage_state_q.rotate[p] = BK(0x15);
    stage_state_q.buttons[0][p] = BK(0x16);
    stage_state_q.buttons[1][p] = BK(0x17);
    stage_state_q.buttons[2][p] = BK(0x18);
    stage_state_q.player = p;
    DAT_8c174df4[p] = 1;
    DAT_8c174dec[p] = 0;
}

/* 8C080AF4: the title menu's state reset: the stack empty, the cursor and the state 0 */
void menu_reset(void)
{
    DAT_8c1e7d14.now.cursor = 0;
    DAT_8c1e7d14.now.state = 0;
    DAT_8c1e7d14.depth = 0;
}

/* 8C080B04: the settings' four lines on the title (title_fade_draw calls it): "DIFFICULTY/" and the
   difficulty's name, "EXTEND/" and the extend setting's first line (then its second, if any, "     "), and
   "PLAYER STOCK/" and the stock, each drawn with text_draw at its place */
void settings_draw(void)
{
    char line_diff[36];
    char line_ext[32];
    char line_stock[32];
    Uint8 ext = BK(0x14);

    sprintf(line_diff, DAT_8c0ded4c + 131, DAT_8c0de740[BK(0x13)]);
    text_draw(0x810102, line_diff, &DAT_8c0de750[0], 0);
    sprintf(line_ext, DAT_8c0ded4c + 145, DAT_8c0de710[ext][0]);
    text_draw(0x810102, line_ext, &DAT_8c0de778[0], 0);
    if (DAT_8c0de710[ext][1] != 0) {
        sprintf(line_ext, DAT_8c0ded4c + 155, DAT_8c0de710[ext][1]);
        text_draw(0x810102, line_ext, &DAT_8c0de7a0[0], 0);
    }
    sprintf(line_stock, DAT_8c0ded4c + 163, BK(0x12));
    text_draw(0x810102, line_stock, &DAT_8c0de7c8[0], 0);
}

/* 8C080C34: the title's fade, each frame, once bank 2 is loaded (fade.loaded 1): the darkness moves 10 a
   frame towards fade (or to it), the screen's fade is set to it, the logo's sprite is drawn while it is not
   full (255), and the settings' lines are drawn */
void title_fade_draw(TitleFade *w)
{
    SpritePos pos;

    if (w->loaded == 1) {
        if (w->fade_now != w->fade) {
            if (w->fade_now > w->fade) {
                if (w->fade_now - w->fade > 10) w->fade_now = w->fade_now - 10;
                else w->fade_now = w->fade;
            } else {
                if (w->fade - w->fade_now > 10) w->fade_now = w->fade_now + 10;
                else w->fade_now = w->fade;
            }
        }
        fade_set(w->fade_now, 0, 0, 0);
        if (w->fade_now != 255) {
            side_pos(1, (NJS_POINT2 *)&pos, 0.0f, 0.0f);
            pos.z = 1.001f;
            sprite_draw_pos(0x4000000, 0x20000, &pos, 0);
        }
        settings_draw();
    }
}

/* 8C080CF8: the menu goes deeper: its cursor and state pushed on its stack, the depth one more */
void menu_push(void)
{
    Uint8 n = DAT_8c1e7d14.depth;

    DAT_8c1e7d14.stack[n].cursor = DAT_8c1e7d14.now.cursor;
    DAT_8c1e7d14.stack[n].state = DAT_8c1e7d14.now.state;
    DAT_8c1e7d14.depth = DAT_8c1e7d14.depth + 1;
}

/* 8C080D20: the menu comes back out: the depth one less, the cursor and state popped from its stack */
void menu_pop(void)
{
    DAT_8c1e7d14.depth = DAT_8c1e7d14.depth - 1;
    DAT_8c1e7d14.now.cursor = DAT_8c1e7d14.stack[DAT_8c1e7d14.depth].cursor;
    DAT_8c1e7d14.now.state = DAT_8c1e7d14.stack[DAT_8c1e7d14.depth].state;
}

/* 8C080D48: the menu's cursor from the pads (the bits 0x10 up, 0x20 down, pressed by either player; nothing
   while a pad holds 0xC0): up goes from hi to lo, wrapping, down from lo to hi (a sound each move) */
void menu_cursor(Sint32 unused, Uint8 lo, Uint8 hi)
{
    Uint32 pressed;

    if (((pad1_q[0]->on | pad1_q[1]->on) & 0xC0) != 0) return;
    pressed = pad1_q[0]->pressed | pad1_q[1]->pressed;
    if (pressed & 0x10) {
        if (DAT_8c1e7d14.now.cursor > lo) DAT_8c1e7d14.now.cursor = DAT_8c1e7d14.now.cursor - 1;
        else DAT_8c1e7d14.now.cursor = hi;
        snd_shot_play(0, 0);
    } else if (pressed & 0x20) {
        if (hi > DAT_8c1e7d14.now.cursor) DAT_8c1e7d14.now.cursor = DAT_8c1e7d14.now.cursor + 1;
        else DAT_8c1e7d14.now.cursor = lo;
        snd_shot_play(0, 0);
    }
}

/* 8C080DC8: a new game's state: the play-players and the stage's flags and counters cleared, each player's
   stats cleared (player_stats_clear 0, 1, 2), the practice flag copied, and the backup's time and the
   game-over counts reset (8C174DFC 1, 8C174DF8 0) */
void game_reset(void)
{
    play_players_q = 0;
    DAT_8c174e54 = 0;
    stage_state_q.unk_04[0] = 0;
    stage_state_q.unk_04[1] = 0;
    stage_state_q.unk_06[0] = 0;
    stage_state_q.unk_06[1] = 0;
    stage_state_q.unk_08[0] = 0;
    stage_state_q.unk_08[1] = 0;
    stage_state_q.unk_18 = 0;
    stage_state_q.unk_5c[1] = 0;
    stage_state_q.unk_5c[0] = 0;
    player_stats_clear(0);
    player_stats_clear(1);
    player_stats_clear(2);
    stage_state_q.unk_17 = DAT_8c174e20 != 0;
    DAT_8c174dfc = 1;
    DAT_8c174df8 = 0;
}

/* 8C080E4C: the title screen's start (menu state 0): a Start button (pad 1, else pad 2) with a credit for that
   player starts the game (the attract off, the sound on, game_reset, the player joins, the menu goes to the
   state 6, leaving); with no Start the title's timer counts, and past 900 frames the attract's demo goes on
   (the next mode from the count of demos, the player's ship set up, the menu leaves) */
void title_start_input(TitleFade *w)
{
    Uint32 start = pad1_q[0]->pressed & 8;
    Uint8 pl;

    if (start != 0 || (pad1_q[1]->pressed & 8) != 0) {
        pl = (start == 0);
        if (credit_enough(pl) != 0) {
            g_attract_q = 0;
            snd_mute = 0;
            game_reset();
            player_join(pl);
            w->next_mode = 5;
            stage_state_q.section = 0;
            snd_midi_play(0, 11);
            menu_reset();
            menu_push();
            DAT_8c1e7d14.now.state = 6;
            return;
        }
    }
    w->timer = w->timer + 1;
    if (w->coin_sound == 0 && w->timer > 900) {
        DAT_8c174e44 = DAT_8c174e44 + 1;
        switch (DAT_8c174e44 % 3) {
        case 0:
            w->next_mode = 11;
            break;
        case 1:
            w->next_mode = 6;
            break;
        case 2:
            w->next_mode = 7;
            break;
        }
        stage_state_q.unk_06[0] = 0;
        player_init(0);
        stage_state_q.section = 0;
        menu_reset();
        menu_push();
        DAT_8c1e7d14.now.state = 6;
    }
}

/* 8C080F6C: a player's stats cleared: for players 0 and 1 the score, the chains and the chain maximum (and
   the byte at +0x5C) to 0; for the player's six play records (8 bytes each) the count and the times to 0 */
void player_stats_clear(Sint32 p)
{
    Uint8 pl = (Uint8)p;
    Sint32 i;

    if (pl < 2) {
        stage_state_q.score[pl] = 0;
        stage_state_q.chain_max[pl] = 0;
        stage_state_q.chains[pl] = 0;
        stage_state_q.unk_5c[pl] = 0;
    }
    for (i = 0; i < 6; i++) {
        stage_state_q.rec[pl][i].unk_04 = 0;
        stage_state_q.rec[pl][i].unk_06 = 0;
        stage_state_q.rec[pl][i].unk_00 = 0;
    }
}

/* 8C080FD8: a player's ship set up (player_join, and the title's and the continue's starts): the player's bit
   in play_mode (a negative p gives none), the stats cleared (player_stats_clear), the score from the stage's
   unk_06 (at most 9), the extend's next score by the extend setting, the stock (the setting less one), and the
   power, the chains, the over counter cleared */
void player_init(Sint32 pl)
{
    Uint8 p = (Uint8)pl;
    Uint32 bit;
    Uint8 v;

    if (pl < 0) bit = 1u >> ((-pl) & 31);
    else bit = 1u << (pl & 31);
    play_mode = play_mode | (Uint8)bit;
    player_stats_clear(pl);
    v = stage_state_q.unk_06[p];
    if (v < 10) stage_state_q.score[p] = v;
    else stage_state_q.score[p] = 9;
    switch (DAT_8c174e10) {
    case 0:
        stage_state_q.extend_at[p] = -1;
        break;
    case 1:
        stage_state_q.extend_at[p] = 2000000;
        break;
    case 2:
        stage_state_q.extend_at[p] = 3000000;
        break;
    case 3:
        stage_state_q.extend_at[p] = 6000000;
        break;
    }
    stage_state_q.lives[p] = DAT_8c174e1c - 1;
    stage_state_q.power[p] = 0;
    stage_state_q.unk_04[p] = 0;
    stage_state_q.chains[p] = 0;
    stage_state_q.chain_max[p] = 0;
    stage_state_q.over[p] = 0;
}

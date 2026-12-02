/* attract.c: the coin-op's credits and messages (INSERT COIN(S), PRESS START ...), the buttons that end the
   attract, and the message that stops the game */
/* The game's enums are an int wide (Sega's NLA_CREDIT_INFO has them: the game reads its Status with mov.l);
   ours are a byte unless this is on. It belongs in match/cflags.txt (-enum int) */
#pragma enumsalwaysint on
#include "sdk.h"
#include <stdio.h>
#include "main.h"
#include "game.h"
#include "sound.h"
#include "text.h"
#include "start.h"
#include "attract.h"

/* The C library's sprintf is at 8C074D0C, which names_sdk.tsv calls sscanf (it calls _fmtout to a string) */
#define sprintf sscanf

void FUN_8c073384(int pl, int sequence);    /* Sega's NAOMI library: nlaChangeCreditSequence */
void FUN_8c073244(NLA_CREDIT_INFO *info);   /* nlaGetCreditData */
int FUN_8c073358(void);                     /* nlaGetCreditSound: 1 a coin went in, 2 it made a credit */
int FUN_8c073394(int pl, int sequence);     /* nlaCheckCreditEnough */

char msg_press_start_button[] = "PRESS START BUTTON";
char msg_press_start[] = "PRESS START";
char msg_please_wait[] = "PLEASE WAIT";
char msg_game_over[] = "GAME OVER";
char msg_press_start_skip[] = "PRESS START TO SKIP";
char msg_insert_coin[] = "INSERT COIN(S)";
char msg_insert_more[] = "INSERT MORE COIN(S)";

SpritePos credit_msg_pos[3][2] = {
    { { 632.0f, 16.0f, 1.0019f, 0.75f, 1.0f } },
    { { 632.0f, 464.0f, 1.0019f, 0.75f, 1.0f } },
    { { 160.0f, 239.0f, 1.0019f, 0.75f, 1.0f } },
};

SpritePos credit_msg_pos2[2] = {
    { 160.0f, 16.0f, 1.0019f, 0.75f, 1.0f },
    { 160.0f, 464.0f, 1.0019f, 0.75f, 1.0f },
};

/* 8C0800D8: the credits each frame (mode_frame's first step): each player's sequence (a continue once they
   have played), the library's numbers; a coin in the attract takes the game to the title; the coin's sound.
   Returns 0 */
Sint32 credit_frame(void)
{
    Sint32 snd;

    FUN_8c073384(0, DAT_8c174df4[0] != -1);
    FUN_8c073384(1, DAT_8c174df4[1] != -1);
    FUN_8c073244(&credit_info);
    snd = FUN_8c073358();
    DAT_8c174d7c = (Uint32)(snd - 1) <= 1;
    if (DAT_8c174d7c != 0 && g_attract_q != 0 && g_mode_prev != 2) {
        snd_stop_all();
        g_mode = 2;
    }
    switch (snd) {
    case 1:
        snd_midi_start(0, 13);
        DAT_8c174d7c = 1;
        break;
    case 2:
        snd_midi_start(0, 14);
        DAT_8c174d7c = 1;
        break;
    default:
        DAT_8c174d7c = 0;
        break;
    }
    return 0;
}

/* 8C0801BC: has player p the credits to start (or, having played, to continue)? */
Sint32 credit_enough(Uint8 p)
{
    return FUN_8c073394(p, DAT_8c174df4[p] != -1);
}

/* 8C0801D4: the credits at the screen's foot: FREE PLAY, or each coin slot's credits (and the coins towards
   the next, when a credit takes more than one) */
void credit_draw(void)
{
    SpritePos pos;
    Sint8 n, i;
    Uint32 k;

    pos.x = 20.0f;
    pos.z = 1.0019f;
    if (credit_info.CoinFlag != 0) {
        pos.y = 240.0f;
        text_draw(0x4000100, "FREE PLAY", &pos, 0);
        return;
    }
    if (credit_info.ChuteType != 0) {
        n = 2;
        pos.sx = 0.625f;
        pos.sy = 1.0f;
    } else {
        n = 1;
    }
    for (i = 0; i < n; i++) {
        if (credit_info.Player[i].BaseRate > 1) {
            if (credit_info.Player[i].Remain != 0) {
                if (credit_info.Player[i].Credit == 0)
                    sprintf(credit_text, "CREDIT(S) %d/%d", credit_info.Player[i].Remain,
                            credit_info.Player[i].BaseRate);
                else
                    sprintf(credit_text, "CREDIT(S)% 2d %d/%d", credit_info.Player[i].Credit,
                            credit_info.Player[i].Remain, credit_info.Player[i].BaseRate);
            } else {
                sprintf(credit_text, "CREDIT(S)% 2d", credit_info.Player[i].Credit, credit_info.Player[i].Remain,
                        credit_info.Player[i].BaseRate);
            }
        } else {
            sprintf(credit_text, "CREDIT(S)% 2d", credit_info.Player[i].Credit);
        }
        if (n == 1) {
            pos.y = 240.0f;
            text_draw(0x4000100, credit_text, &pos, 0);
        } else if (i == 0) {
            pos.y = 80.0f;
            text_draw(2, credit_text, &pos, 0);
        } else {
            pos.y = 400.0f;
            text_draw(0x202, credit_text, &pos, 0);
        }
    }
}

/* 8C080370: the message on a player's side (p 0 or 1), or in the middle (2: the attract's), blinking: GAME OVER
   while that lasts, PLEASE WAIT, or what the credits allow: INSERT COIN(S), INSERT MORE COIN(S), PRESS START */
void credit_msg_draw(Sint32 p)
{
    Uint32 bit = 1 << p;
    Uint32 flags;
    Sint8 i;

    if (stage_state_q.playing & bit) return;
    if (stage_state_q.no_join & bit) return;
    if (stage_state_q.no_pause != 0) return;
    if (g_mode != 0) return;
    if ((Uint8)p < 2 && stage_state_q.over[(Uint8)p] != 0) stage_state_q.over[(Uint8)p]--;
    if ((g_frame & 63) >= 32) return;
    if ((Uint8)p < 2) {
        if ((Uint8)p == 0) flags = 0x4000000;
        else flags = 0x4000200;
        if (stage_state_q.no_join != 0 || ((DAT_8c174e54 | DAT_8c174e50) & bit)) {
            credit_msg = msg_please_wait;
        } else if (stage_state_q.over[(Uint8)p] != 0) {
            credit_msg = msg_game_over;
        } else {
            switch (credit_info.Player[(Uint8)p].Status) {
            case 0:
                credit_msg = msg_insert_coin;
                break;
            case 1:
                flags = (flags | 2) & ~0x4000000;
                credit_msg = msg_insert_more;
                break;
            case 2:
                credit_msg = msg_press_start;
                break;
            }
        }
        text_draw(flags, credit_msg, credit_msg_pos[(Uint8)p], 0);
        return;
    }
    if (g_attract_q == 0 && g_mode_prev == 11) {
        credit_msg = msg_press_start_skip;
        flags = 0x4000500;
    } else if (credit_info.ChuteType != 0) {
        for (i = 0; i < 2; i++) {
            if (i == 0) flags = 0x4000400;
            else flags = 0x4000600;
            switch (credit_info.Player[i].Status) {
            case 0:
                credit_msg = msg_insert_coin;
                break;
            case 1:
                flags = (flags | 2) & ~0x4000000;
                credit_msg = msg_insert_more;
                break;
            case 2:
                credit_msg = msg_press_start;
                break;
            }
            text_draw(flags, credit_msg, &credit_msg_pos2[i], 0);
        }
        return;
    } else {
        flags = 0x4000500;
        switch (credit_info.Player[0].Status) {
        case 0:
            credit_msg = msg_insert_coin;
            break;
        case 1:
            credit_msg = msg_insert_more;
            break;
        case 2:
            credit_msg = msg_press_start_button;
            break;
        }
    }
    text_draw(flags, credit_msg, credit_msg_pos[(Uint8)p], 0);
}

/* 8C080688: game_frame's first check, in the attract: Start of a player who may start takes the game to the
   title (not from the title or scene 4), a shot button to scene 4. Returns 1 when it did (the frame's tasks
   are not run), else 0 */
Sint32 attract_input_q(void)
{
    Uint8 prev;

    if (g_attract_q == 0) return 0;
    if (g_mode != 0) return 0;
    prev = g_mode_prev;
    if (prev != 2 && prev != 4) {
        if (credit_info.Player[0].Status == 2 && (pad1_q[0]->pressed & PAD_START)) {
            snd_stop_all();
            g_mode = 2;
            return 1;
        }
        if (credit_info.Player[1].Status == 2 && (pad1_q[1]->pressed & PAD_START)) {
            snd_stop_all();
            g_mode = 2;
            return 1;
        }
    }
    if (prev != 4 && ((pad1_q[0]->pressed & (PAD_B1 | PAD_B2 | PAD_B3)) ||
                      (pad1_q[1]->pressed & (PAD_B1 | PAD_B2 | PAD_B3)))) {
        snd_stop_all();
        DAT_8c174e08 = 1;
        g_mode = 4;
        return 1;
    }
    return 0;
}

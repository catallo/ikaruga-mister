/* cont.c: the game over and the continue prompt: GAME OVER's task (its fade and message, then the next scene),
   the start of the game over, a player's continue prompt (the count, Start with a credit) and its task. */
#include <stdio.h>
#include "sdk.h"
#include "task.h"
#include "screen.h"
#include "sound.h"
#include "sprite.h"
#include "text.h"
#include "backup.h"
#include "attract.h"
#include "main.h"
#include "game.h"
#include "script.h"
#include "cont.h"

void FUN_8c080a20(void);                /* the scene after the game over's message: the ranking's set-up (scene 4) */
void FUN_8c080a74(Sint32 pl);           /* a player's game ended: the operator's flag (players_add_06 is the score) */
void players_add_06(Uint8 pl);          /* 8C0825DC: stage_state_q +0x06[pl] += +0x08[pl] unless 0xFF */
extern Uint8 DAT_8c174e20;              /* not 0: the game was started from the practice: the message goes to the title */
extern Uint8 DAT_8c1e7cc8;
extern Sint32 p1_state_q[];             /* each player's state at 16-byte steps: 0 INSERT COIN, 1 MORE, 2 PRESS START */
extern SpritePos DAT_8c0e00a4[];        /* the continue prompt's place, 0x14 a player (two) */
extern Sint32 DAT_8c175098;             /* 0 when a fade starts (game_over_begin) */
/* the game's strings of this part (the pool of the file before, at 8C0E018C): "CONTINUE? %d" at +3, "PLEASE WAIT"
   +0x10, "Continue? %d" +0x1C, "INSERT COIN(S)" +0x29, "INSERT MORE COIN(S)" +0x38, "PRESS START" +0x4C */
extern char DAT_8c0e018c[];
#define STR_CONTINUE(s) ((char *)DAT_8c0e018c + (s))

/* 8C083B30: GAME OVER's task (a draw routine, work 4 bytes): the screen fades to black over 180 frames, then the
   message is shown for 120 frames, after which the scene changes: the ranking (scene 4) if the game was not from
   the practice, else the title (scene 2) */
void game_over_draw(GameOverWork *w)
{
    SpritePos pos;
    Uint8 i;

    if (w->state == 0) {
        if (w->frames < 0xB4) {
            if (w->alpha != 0xFF) w->alpha += 5;
            w->frames++;
        } else {
            for (i = 0; i < 7; i++)
                task_list_free(i, 200);
            w->frames = 0;
            w->state++;
        }
    } else if (w->state == 1) {
        Uint16 f = w->frames;
        w->frames = f + 1;
        if (f > 0x78) {
            if (DAT_8c174e20 == 0) {
                FUN_8c080a20();
                DAT_8c174e0c = 1;
                g_mode = 4;
                DAT_8c1e7cc8 = 1;
                return;
            }
            g_mode = 2;
            DAT_8c174e4c = 0;
            snd_mute = 0;
            stage_state_q.flags[3] = 0;
            return;
        }
        if (w->frames > 0x3C && w->alpha > 5) w->alpha -= 5;
    }
    side_pos(1, (NJS_POINT2 *)&pos, 0.0f, 0.0f);
    pos.z = 1.0019f;
    ((Uint8 *)&draw_color_a)[3] = w->alpha;
    sprite_draw_pos(0x2500000C, 0x11A00, &pos, 0);
    sprite_draw_pos(0x2500000C, 0x11A01, &pos, 0);
}

/* 8C083C90: the game over starts when no player is left in the game: its task (game_over_draw, list 0) and the
   fade. Returns 1 while a player is still in (or a continue is running); 0 once the game over runs */
Sint32 game_over_begin(void)
{
    GameOverWork *w;

    if (stage_state_q.flags[3] != 0) return 0;
    if (DAT_8c174e4c != 0) return 1;
    if (stage_state_q.flags[4] != 0) return 1;
    if (stage_state_q.flags[2] != 0) return 1;
    DAT_8c174e54 |= 3;
    pause_end = 1;
    stage_state_q.flags[3] = 1;
    w = task_create(0, (void (*)(void *))game_over_draw, sizeof(GameOverWork), 0);
    if (w != 0) {
        ((Task *)w - 1)->level = 0xC9;
        fade_stop();
        DAT_8c175098 = 0;
        fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 0xB4);
        fade_lock = 1;
        w->alpha = 0;
        w->frames = 0;
        w->state = 0;
    }
    snd_stop_all();
    snd_midi_play(0, 59);
    snd_mute = 1;
    backup_add_time();
    return 0;
}

/* 8C083D94: a player's continue prompt, drawn each frame: "Continue? n" (the count, from the stage's continues)
   while the count runs, else INSERT COIN(S), INSERT MORE COIN(S) or PRESS START by the player's state. Returns 0
   while it runs; 1 when the count has run out with no continues left (the player's game ends); 2 when the player
   pressed Start with a credit (he continues). */
Sint32 continue_prompt(ContWork *w)
{
    Uint32 flags = 0x4000000;
    Sint32 ret;
    char buf[32];

    if (w->pl == 1) flags = 0x4000200;
    if (stage_state_q.flags[2] == 0) {
        if ((pad1_q[w->pl]->pressed & 8) == 0 || credit_enough(w->pl) == 0) {
            if ((g_frame & 0x7f) < 0x40) {
                sprintf(buf, STR_CONTINUE(0x1C), stage_state_q.continues);
            } else {
                switch (p1_state_q[w->pl * 4]) {
                case 0:
                    sprintf(buf, STR_CONTINUE(0x29));
                    break;
                case 1:
                    sprintf(buf, STR_CONTINUE(0x38));
                    flags = (flags & 0xFBFFFFFF) | 2;
                    break;
                case 2:
                    sprintf(buf, STR_CONTINUE(0x4C));
                    break;
                }
            }
            if (stage_state_q.unk_18 == 0 ||
                (DAT_8c1e7e88[0]->state == 4 && DAT_8c1e7e88[1]->state == 4)) {
                if ((g_frame & 0x3f) < 0x20) text_draw(flags, buf, &DAT_8c0e00a4[w->pl], 0);
            } else if ((g_frame & 0xff) > 0x7f && (g_frame & 0x3f) < 0x20) {
                text_draw(flags, buf, &DAT_8c0e00a4[w->pl], 0);
            }
            if (stage_state_q.continue_timer < 0x78 && (pad1_q[w->pl]->pressed & 6) != 0)
                stage_state_q.continue_timer = 0;
            if (stage_state_q.continues == 0 && stage_state_q.continue_timer == 0) ret = 1;
            else ret = 0;
        } else {
            ret = 2;
        }
    } else {
        if ((g_frame & 0x3f) < 0x20) text_draw(flags, STR_CONTINUE(0x10), &DAT_8c0e00a4[w->pl], 0);
        ret = 0;
    }
    return ret;
}

/* 8C083FA0: a player's continue prompt, drawn each frame (its task, work 6 bytes): on 1 (no continue) the player's
   game is counted and the task ends, and the game over starts once nobody is left; on 2 (Start with a credit) the
   player continues: the sound, the score's add, and the task ends */
void continue_player_draw(ContWork *w)
{
    Sint32 r = continue_prompt(w);

    if (r == 1) {
        if (game_over_begin() != 0) {
            DAT_8c174e54 &= ~(1 << w->pl);
            stage_state_q.unk_24[w->pl] = 0x7F;
        }
        w->state = 0;
        stage_state_q.flags[1] &= ~(1 << w->pl);
        backup_add_game(w->pl);
        task_end(w);
    } else if (r == 2) {
        w->state = 0;
        backup_add_game(w->pl);
        snd_midi_play(0, 11);
        players_add_06(w->pl);
        FUN_8c080a74(w->pl);
        DAT_8c174e54 &= ~(1 << w->pl);
        DAT_8c174e34 &= ~(1 << w->pl);
        if (DAT_8c174e38 == 0) pause_end = 1;
        task_end(w);
    }
}

/* 8C0840B0: a continue prompt's end: a player who has left the prompt with its state set is counted and out */
void continue_player_end(ContWork *w)
{
    Uint8 bit = (Uint8)(1 << (w->pl & 0x1f));

    if (w->state != 0) {
        DAT_8c174e54 &= ~bit;
        stage_state_q.unk_24[w->pl] = 0x7F;
        backup_add_game(w->pl);
    }
}

/* 8C0840F4: a player's continue prompt starts (pl): the player's bit in flags[1] (the game is played), its
   count of 9 continues and a timer of 127 frames, the task (list 0, work 6 bytes) unless the game is in scene 12 */
void continue_player_create(Sint32 pl)
{
    Uint8 bit;
    ContWork *w;

    if (pl < 0) bit = (Uint8)(1 >> ((~pl & 0x1F) + 1));
    else bit = (Uint8)(1 << (pl & 0x1F));
    stage_state_q.flags[1] |= bit;
    ((Uint8 *)&stage_state_q)[0x08 + (pl & 0xFF)] = 1;     /* +0x08 */
    if (g_mode_prev != 12) {
        w = task_create(0, (void (*)(void *))continue_player_draw, sizeof(ContWork), 0);
        if (w != 0) {
            ((Task *)w - 1)->level = 200;
            ((Task *)w - 1)->end = (void (*)(void *))continue_player_end;
            w->pl = (Uint8)pl;
            w->unk_01 = 0;
            stage_state_q.continues = 9;
            stage_state_q.continue_timer = 0x7F;
            w->state = 1;
        }
    }
}

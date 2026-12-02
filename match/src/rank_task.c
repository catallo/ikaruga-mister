/* rank_task.c: the ranking's task after a game (rank_task: the name is typed, then the boards are shown and the
   task ends), its start (rank_start), the end of a player's game in a stage (stage_rank_end: the score is
   recorded, and the ranking starts if the score makes a board, else the continue prompt), and the name entry's
   input each frame (name_input). NOTES.md, "The game's top level". */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "sound.h"
#include "padrep.h"
#include "game.h"
#include "script.h"
#include "cont.h"
#include "score.h"
#include "rank.h"
#include "rank_task.h"

void FUN_8c07fe10(void);                /* pad_repeat_frame: the pads' repeats (padrep.h) */
extern Uint8 DAT_8c174e34;              /* the players whose game is ended (game.h's DAT_8c174e34) */

/* 8C084FCC: each frame of the name entry: left and right change the letter (wrapping A to ED's code), a button
   takes it: the letter's place, or on the controls row BS or ED (ED on the letter n, BS on m or after blink 0) */
void name_input(NameWork *w)
{
    Uint8 pl = w->pl;

    FUN_8c07fe10();
    if ((pad1_q[pl]->pressed & 7) == 0) {
        if (w->cursor < 3) {
            if ((pad_repeat[pl] & 0x40) == 0) {
                if ((pad_repeat[pl] & 0x80) != 0) {
                    snd_midi_play(0, 0x1A);
                    w->letter++;
                }
            } else {
                snd_midi_play(0, 0x1A);
                w->letter--;
            }
            if (w->letter < 0x41) w->letter = 0x6E;
            else if (w->letter > 0x6E) w->letter = 0x41;
            w->name[w->cursor] = (Uint8)name_char(w->letter);
        } else if ((pad_repeat[pl] & 0xC0) != 0) {
            snd_midi_play(0, 0x1A);
            w->blink ^= 1;
        }
    } else if (w->letter == 0x6E) {
        name_finish(w);
    } else if (w->letter == 0x6D || w->blink == 0) {
        name_back(w);
    } else {
        name_next(w);
    }
}

/* 8C0850C4: the ranking's task (its draw routine; work 0x10 on list 5, no update): the name entry for 0x744 frames
   (name_input; name_finish when the time is up), then the boards for 90 frames (the ranking; the blinking flag), then
   the player's continue prompt starts and the task ends */
void rank_task(NameWork *w)
{
    draw_color_b = 0xFFFF0000;
    switch (w->state) {
    case 0:
        pad_repeat_init(0);
        w->timer = 0;
        w->letter = 0x41;
        w->cursor = 0;
        w->blink = 1;
        w->name[0] = 0x20;
        w->name[1] = 0x20;
        w->name[2] = 0x20;
        w->nul = 0;
        w->state++;
        /* fall through */
    case 1:
        w->timer++;
        if (w->timer > 0x744) name_finish(w);
        else name_input(w);
        rank_draw(w, 0);
        break;
    case 2:
        if (w->frames++ > 90) {
            if (g_mode_prev == 12) w->state += 2;
            else w->state++;
        }
        rank_draw(w, (g_frame & 2) != 0 ? 0x10000000 : 0);
        break;
    case 3:
        continue_player_create(w->pl);
        /* fall through */
    case 4:
        stage_state_q.flags[2] &= (Uint8)~(1 << w->pl);
        task_end(w);
        break;
    }
}

/* 8C08559C: the ranking starts for player pl: the player is out of joining, and its ranking task is made (work
   0x10 on list 5, level 200) */
void rank_start(Uint32 pl)
{
    NameWork *w;

    stage_state_q.flags[2] |= (Uint8)(1 << pl);
    w = task_create(0, (void (*)(void *))rank_task, 0x10, 5);
    if (w != 0) {
        ((Task *)w - 1)->level = 200;
        w->pl = (Uint8)pl;
        w->state = 0;
    }
}

/* 8C0855EC: a player's game ended in the stage: the player's bit in DAT_8c174e34 is set; unless the gauge is held,
   the player's record of the stage is made; then, unless the game is in its second part (unk_17 set), the score is
   checked against the boards: a board takes it and the ranking starts, else the continue prompt for the player. With
   both players joined (unk_18) the two players' scores are put together. */
void stage_rank_end(Uint32 pl)
{
    DAT_8c174e34 |= (Uint8)(1 << pl);
    if (stage_state_q.flags[7] == 0) score_record_stage(pl);
    if (stage_state_q.unk_17 == 0) {
        if (rank_check(pl) != 0) {
            rank_start(pl);
            return;
        }
    } else if (stage_state_q.unk_18 != 0) {
        score_both();
    }
    continue_player_create(pl);
}

/* mode_sel_update.c: the mode select's update (mode_sel_update.h): the options slide in and the cursor chooses (the three-option
   layout of the backup's byte 3 first, then the two-option one after the blink), the choice is made by a pad or when the
   time runs out, and the scene then goes on to 6 or 11 when the fade is over. */
#include "sdk.h"
#include "game.h"
#include "sound.h"
#include "screen.h"
#include "script.h"
#include "mode_sel.h"
#include "mode_sel_update.h"

extern Uint8 play_mode;                 /* 8C174E4C: the players in play (bits 0 and 1) */
extern Uint8 DAT_8c1e4057;              /* the backup's byte 0x13: 3 for the three options */
extern Uint16 mode_sel_snd[3];          /* 8C114D80 (mode_sel.c): the sound of each option */

/* 8C0D0E88: the mode select's update. 0: the screen and options' alphas rise over 45 frames, then the slide numbers are set and
   the state is 1 (three options, the cursor on the middle) or 6; 1 and 6: the options slide in, then the cursor's sound;
   2 and 7: the arrows' alphas rise over 30 frames, then (and in 3 and 8) the time counts down (when it ends the cursor's
   option is chosen) and each player in play moves the cursor (3: mode_sel_cursor; 8: the two options', the second player's
   move always sounding), or chooses (any of the four buttons, when the timer is 0; in 8 with the screen faded out);
   4 and 5: the time is 0x293 and the arrow blinks for 30 frames, then the layout is the two-option one; 9: the arrow blinks until
   the fade is over, then scene 6 (the first option) or 11 (the second, with the stage's byte 0x17 set). From state 2 on (not 6)
   the options' alphas go to lit (for the cursor's) or dim and the marks' alphas go down. */
void mode_sel_update(ModeSelUpdWork *w)
{
    Sint32 i, n, d;

    switch (w->state) {
    case 0:
        w->fade = (Sint16)w->count * 0xFF / 0x2D;
        w->lit[2] = w->lit[1] = w->lit[0] = (Sint16)w->count * 0x3F / 0x2D;
        w->count++;
        if ((Sint16)w->count > 0x2D) {
            w->count = 0x1E;
            w->vel = -1020.0f / (Float)(w->count - 1);
            w->acc = w->vel / (Float)(Sint16)w->count;
            if (DAT_8c1e4057 == 3) {
                w->cursor = 1;
                w->three = 1;
                w->state = 1;
            } else {
                w->state = 6;
            }
        }
        break;
    case 1:
        w->x += w->vel;
        w->vel -= w->acc;
        w->count--;
        if ((Sint16)w->count == 0) {
            w->state++;
            w->timer = 30;
            snd_midi_play(NULL, mode_sel_snd[w->cursor]);
        }
        break;
    case 2:
        w->arrow = (Sint16)w->count * 0xFF / 0x1E;
        w->mark[1] = w->mark[0] = (Sint16)w->count * 0x5F / 0x1E;
        w->count++;
        if ((Sint16)w->count > 0x1E) {
            w->count = 0;
            w->state++;
        }
    case 3:
        if (--w->frames == 0) {
            mode_sel_pick((ModeSelWork *)w);
            w->state++;
            break;
        }
        if ((play_mode & 1) != 0) {
            if (w->timer == 0 && (pad1_q[0]->pressed & 0xF) != 0) {
                mode_sel_pick((ModeSelWork *)w);
                w->state++;
                break;
            }
            mode_sel_cursor((ModeSelWork *)w, 0);
        }
        if ((play_mode & 2) != 0) {
            if (w->timer == 0 && (pad1_q[1]->pressed & 0xF) != 0) {
                mode_sel_pick((ModeSelWork *)w);
                w->state++;
                break;
            }
            mode_sel_cursor((ModeSelWork *)w, 1);
        }
        if (w->timer != 0) {
            w->timer--;
        }
        break;
    case 4:
        w->frames = 0x293;
        w->blink = 30;
        w->state++;
    case 5:
        w->blink--;
        if (w->blink == 0) {
            w->x = 770.0f;
            w->count = 30;
            w->vel = -1020.0f / (Float)(w->count - 1);
            w->acc = w->vel / (Float)(Sint16)w->count;
            w->lit[2] = w->lit[1] = w->lit[0] = 0x3F;
            w->arrow = 0;
            w->three = 0;
            w->cursor = 0;
            w->state++;
        } else {
            w->arrow = (w->blink & 2) != 0 ? 0xFF : 0x1F;
        }
        break;
    case 6:
        w->x += w->vel;
        w->vel -= w->acc;
        w->count--;
        if ((Sint16)w->count == 0) {
            w->state++;
            w->timer = 30;
            snd_midi_play(NULL, w->cursor == 0 ? 0x104 : 0x105);
        }
        break;
    case 7:
        w->arrow = (Sint16)w->count * 0xFF / 0x1E;
        w->mark[1] = w->mark[0] = (Sint16)w->count * 0x5F / 0x1E;
        w->count++;
        if ((Sint16)w->count > 0x1E) {
            w->count = 0;
            w->state++;
        }
    case 8:
        if (--w->frames == 0) {
            fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
            snd_midi_play(NULL, 0x106);
            w->state = 9;
            break;
        }
        if ((play_mode & 1) != 0) {
            if (w->timer == 0 && (pad1_q[0]->pressed & 0xF) != 0) {
                fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
                snd_midi_play(NULL, 0x106);
                w->state++;
                break;
            }
            if ((pad1_q[0]->pressed & 0x10) != 0) {
                if (w->cursor != 0) {
                    w->cursor--;
                    w->timer = 30;
                    w->mark[0] = 0xFF;
                    snd_midi_play(NULL, w->cursor == 0 ? 0x104 : 0x105);
                }
            } else if ((pad1_q[0]->pressed & 0x20) != 0) {
                if (w->cursor == 0) {
                    w->cursor++;
                    w->timer = 30;
                    w->mark[1] = 0xFF;
                    snd_midi_play(NULL, w->cursor == 0 ? 0x104 : 0x105);
                }
            }
        }
        if ((play_mode & 2) != 0) {
            if (w->timer == 0 && (pad1_q[1]->pressed & 0xF) != 0) {
                fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
                snd_midi_play(NULL, 0x106);
                w->state++;
                break;
            }
            if ((pad1_q[1]->pressed & 0x10) != 0) {
                if (w->cursor != 0) {
                    w->cursor--;
                }
                w->timer = 30;
                w->mark[0] = 0xFF;
                snd_midi_play(NULL, w->cursor == 0 ? 0x104 : 0x105);
            } else if ((pad1_q[1]->pressed & 0x20) != 0) {
                if (w->cursor == 0) {
                    w->cursor++;
                }
                w->timer = 30;
                w->mark[1] = 0xFF;
                snd_midi_play(NULL, w->cursor == 0 ? 0x104 : 0x105);
            }
        }
        if (w->timer != 0) {
            w->timer--;
        }
        break;
    case 9:
        w->arrow = (w->count & 2) != 0 ? 0xFF : 0x1F;
        w->count++;
        if (fade_busy == 0) {
            DAT_8c174e40 = (Uint8)w->cursor;
            if (DAT_8c174e40 != 0) {
                stage_state_q.unk_17 = 1;
                g_mode = 11;
            } else {
                g_mode = 6;
            }
        }
        break;
    }
    if ((w->state > 1 && w->state < 6) || w->state > 6) {
        n = w->three == 0 ? 2 : 3;
        for (i = 0; i < n; i++) {
            if (w->cursor == i) {
                d = 0xFF - w->lit[i];
                if (d > 0x10) {
                    d = 0x10;
                }
                w->lit[i] += d;
            } else {
                d = w->lit[i] - 0x3F;
                if (d > 0x10) {
                    d = 0x10;
                }
                w->lit[i] -= d;
            }
            d = w->mark[i] - 0x5F;
            if (d > 8) {
                d = 8;
            }
            w->mark[i] -= d;
        }
    }
    stage_join_both();
}

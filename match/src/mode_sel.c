/* mode_sel.c: the mode select (scene 5): its bank (MDSEL, with the sound bank SFX_MDSEL.BIN), its start (the task
   that holds its state, the fades and the sound), the cursor (moved by a pad, with the sound of the option) and the
   choice (the cursor's option to the globals, the select sound). */
#include "sdk.h"
#include "task.h"
#include "loader.h"
#include "sound.h"
#include "screen.h"
#include "camera.h"
#include "game.h"
#include "mode_sel.h"

extern LoadEntry PTR_8c115a5c[];        /* 8C115A5C: the mode select's bank table */
extern Uint8 DAT_8c174e18;
extern Uint8 DAT_8c1e4057;              /* the backup's byte 0x13 (8C1E4057): 3 for the one bank setting */
extern void FUN_8c0d081c(void);         /* 8C0D081C: the mode select's set-up (not named here) */
extern void mode_sel_update(void *work);   /* 8C0D0E88: the mode select's update (mode_sel_update.c) */
extern void mode_sel_draw(void *work);   /* 8C0D0914: its draw (mode_sel_draw.c) */

Uint16 mode_sel_snd[3] = { 0x101, 0x102, 0x103 };      /* 8C114D80: the sound of each option (the cursor's) */

/* 8C0D1568: the mode select's bank MDSEL (bank 2) by name, bank_load_ex */
void mode_sel_bank(Sint32 async)
{
    bank_load_ex(async, "MDSEL", 2, PTR_8c115a5c);
}

/* 8C0D1580: scene 5, the mode select: its sound bank and bank, the camera, the set-up, the task (0x24 bytes) with
   its state, the screen faded up over 30 frames, the sound 0x100 */
Sint32 mode05_modesel(void)
{
    ModeSelWork *w;

    sfx_bank_load_q("SFX_MDSEL.BIN", 1);
    mode_sel_bank(0);
    stage_cam_create_q(0);
    FUN_8c0d081c();
    w = task_create(mode_sel_update, mode_sel_draw, 0x24, 0);
    if (w != NULL) {
        w->unk_00 = 770.0f;
        w->unk_10 = 0;
        w->unk_12 = 0;
        w->cursor = 0;
        w->arrow_fwd = 0;
        w->arrow_back = 0;
        w->unk_1C = 0;
        w->unk_1A = 0;
        w->unk_19 = 0;
        w->unk_18 = 0;
        if (DAT_8c1e4057 == 3) {
            w->unk_22 = 1;
            w->unk_0C = 0x4EB;
        } else {
            w->unk_22 = 0;
            w->unk_0C = 0x293;
        }
    }
    fade_set(0xFF, 0, 0, 0);
    fade_start(0, 0, 0, 0, 30);
    snd_midi_play_wait(0, 6);
    snd_midi_play(NULL, 0x100);
    return 0;
}

/* 8C0D0DD8: the mode select's choice: the cursor's option is the globals DAT_8c174e14 and DAT_8c174e18, and the
   sound 0x106 plays */
void mode_sel_pick(ModeSelWork *w)
{
    DAT_8c174e14 = DAT_8c174e18 = (Uint8)w->cursor;
    snd_midi_play(NULL, 0x106);
}

/* 8C0D0DFC: the mode select's cursor, moved by a pad (pad 0 or 1): bit 0x10 back one (when not at 0), bit 0x20 forward
   one (when below 2), either with its arrow lit, its timer 30 and the option's sound; nothing else */
void mode_sel_cursor(ModeSelWork *w, Uint8 pad)
{
    Uint32 pressed = pad1_q[pad]->pressed;

    if (pressed & 0x10) {
        if (w->cursor != 0) {
            w->cursor--;
            w->timer = 30;
            w->arrow_back = 0xFF;
            snd_midi_play(NULL, mode_sel_snd[w->cursor]);
        }
    } else if (pressed & 0x20) {
        if (w->cursor < 2) {
            w->cursor++;
            w->timer = 30;
            w->arrow_fwd = 0xFF;
            snd_midi_play(NULL, mode_sel_snd[w->cursor]);
        }
    }
}

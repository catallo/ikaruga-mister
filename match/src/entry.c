/* entry.c: the name entry's input (name_input, each frame): the letter under the cursor chosen with left and
   right, the letter taken with a button, the controls (BS, ED) and the step to the next letter. NOTES.md,
   "The game's top level". */
#include "sdk.h"
#include "game.h"
#include "sound.h"
#include "rank.h"

void FUN_8c07fe10(void);                /* pad_repeat_frame: the pads' repeat (DAT_8c1e7d0c) */
extern Uint32 DAT_8c1e7d0c[2];          /* each player's pad as 8C07FD70 makes it: pressed, and repeated while held */

/* 8C084EE4: a letter taken back (a button on BS): the place before, its letter becomes the one there, the controls
   show (blink); the letter the cursor left becomes a space */
void name_back(NameWork *w)
{
    snd_shot_play(0, 1);
    if (w->cursor != 0) {
        if (w->cursor < 3) w->name[w->cursor] = 0x20;
        w->cursor--;
        w->letter = (Uint8)name_code(w->name[w->cursor]);
        w->blink = 1;
    }
}

/* 8C084F2C: the letter under the cursor is taken (the next place); on the controls row (3) the name is entered */
void name_next(NameWork *w)
{
    if (w->cursor == 3) snd_midi_play(0, 0xC);
    else snd_midi_play(0, 0x18);
    if (w->cursor < 3) w->name[w->cursor] = (Uint8)name_char(w->letter);
    else rank_enter(w->pl, w);
    w->cursor++;
}

/* 8C084F8C: the rest of the name is spaces, and the name is taken */
void name_finish(NameWork *w)
{
    w->letter = 0x6C;
    while (w->cursor < 3) {
        w->name[w->cursor] = (Uint8)name_char(w->letter);
        w->cursor++;
    }
    name_next(w);
}

/* pause.h: the pause menu (match/src/pause.c): its task (Continue Game, Restart in practice, Quit), the press
   that starts it, and its text. NOTES.md, "The game's top level". */
#ifndef PAUSE_H
#define PAUSE_H

#include "sdk.h"
#include "main.h"

/* the pause menu's task work (8 bytes, a draw routine on list 6): the pause's players, the menu's item */
typedef struct PauseWork {
    Uint8 seen[2];                  /* +0: each player's Start has gone down, to be let go (pause_press) */
    Uint8 on;                       /* +2: 1 while the menu is up (a Start press toggles it) */
    Uint8 item;                     /* +3: the item chosen: 0 Continue Game, 1 Quit (or Restart in practice), 2 Quit */
    Sint32 frames;                  /* +4: the menu's frames (its arrow blinks: 24 of 32) */
} PauseWork;

void pause_init(PauseWork *w);                  /* 8C08566C */
void pause_press(Uint8 *seen, Uint32 pl);       /* 8C085688 */
void pause_text(char *s, Float y, Float x);     /* 8C0856E4 */
void pause_menu(PauseWork *w);                  /* 8C085734 */
void pause_menu_create(void);                   /* 8C085B58 */

#endif

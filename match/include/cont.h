/* cont.h: the game over and the continue prompt (match/src/cont.c): GAME OVER's task, the start of the game
   over, and a player's continue prompt with its task. NOTES.md, "The game's top level" (the stage) and "Stage
   scripts"; the stage's own flags are in script.h (stage_state_q). */
#ifndef CONT_H
#define CONT_H

#include "sdk.h"

/* GAME OVER's task work (game_over_begin): 4 bytes, a draw routine on list 0 */
typedef struct GameOverWork {
    Uint8 state;                    /* 0: the fade to black (180 frames), 1: the message, then the scene changes */
    Uint8 alpha;                    /* the message's alpha: up by 5 a frame, then down by 5 after 60 frames */
    Uint16 frames;                  /* frames of the state */
} GameOverWork;

/* a player's continue prompt, work 6 bytes, a draw routine on list 0 (continue_player_create) */
typedef struct ContWork {
    Uint8 pl;                       /* the player (0 or 1) */
    Uint8 unk_01;
    Uint8 state;                    /* 1 while the prompt runs; 0 once the player's game has ended */
    Uint8 unk_03[3];
} ContWork;

void game_over_draw(GameOverWork *w);           /* 8C083B30 */
Sint32 game_over_begin(void);                   /* 8C083C90 */
Sint32 continue_prompt(ContWork *w);            /* 8C083D94 */
void continue_player_draw(ContWork *w);         /* 8C083FA0 */
void continue_player_end(ContWork *w);          /* 8C0840B0 */
void continue_player_create(Sint32 pl);         /* 8C0840F4 */

#endif

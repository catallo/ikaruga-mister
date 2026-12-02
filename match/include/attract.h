/* attract.h: the credits and the messages of the coin-op (INSERT COIN(S), PRESS START ...), the attract's
   buttons (match/src/attract.c); the message that stops the game (match/src/fatal.c) */
#ifndef ATTRACT_H
#define ATTRACT_H

#include "sdk.h"
#include "sprite.h"

extern char msg_press_start_button[];
extern char msg_press_start[];
extern char msg_please_wait[];
extern char msg_game_over[];
extern char msg_press_start_skip[];
extern char msg_insert_coin[];
extern char msg_insert_more[];
extern SpritePos credit_msg_pos[3][2];  /* where credit_msg_draw writes: player 1's side, player 2's, the middle */
extern SpritePos credit_msg_pos2[2];    /* with a coin slot each: player 1's and player 2's at the screen's top */
extern char credit_text[32];            /* the credits line being drawn */
extern char *credit_msg;                /* the message credit_msg_draw chose */

Sint32 credit_frame(void);
Sint32 credit_enough(Uint8 p);
void credit_draw(void);
void credit_msg_draw(Sint32 p);
Sint32 attract_input_q(void);
void fatal_msg(char *msg);

#endif

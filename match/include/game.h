/* game.h: the game's top level (match/src/game.c): its set-up, the scenes (g_mode) and a frame of the tasks.
   NOTES.md, "The game's top level". */
#ifndef GAME_H
#define GAME_H

#include "sdk.h"
#include "main.h"

/* x, a Uint8, read so that our CodeWarrior (2.4) extends it once. Written plainly, ours extends a byte twice
   when it compares it or switches on it, which the game's compiler never does (NOTES.md, "Matching": the second
   of the things ours cannot do); read as a signed byte and cast, it comes out as the game has it. When the
   game's own compiler is found, this is (x). Used only where it makes a routine the game's, byte for byte. */
#define U8(x) ((Uint8)*(Sint8 *)&(x))

extern Switch sw_service;           /* the service switch: the board's, or either player's on the JVS board */
extern Switch sw_test;              /* the test switch: the board's or the JVS board's. Pressed: the game ends */
extern Pad *pad1_q[2];              /* each player's buttons (pad2_q is pad1_q[1]) */
extern NLA_CREDIT_CONF *credit_conf;    /* the coin settings, from the NAOMI library */
extern Uint8 DAT_8c174d7c;
extern NLA_CREDIT_INFO credit_info; /* the credits; Player[n].Status is p1_state_q, p2_state_q */
extern Sint32 DAT_8c174dec[2];      /* two counters of frames, stopped while DAT_8c174e38 is set */
extern Sint8 DAT_8c174df4[2];        /* game_init sets both to -1 */
extern Sint32 DAT_8c174df8;         /* a third counter of frames, stopped with them */
extern Sint8 DAT_8c174dfc;           /* game_init sets it to -1 */
extern Sint32 g_frame;              /* frames since the start, paused or not */
extern Sint32 g_frame_run;          /* frames of tasks run (not counted while paused) */
extern Uint8 DAT_8c174e08;
extern Uint8 DAT_8c174e0c;
extern Uint8 DAT_8c174e14;
extern Uint8 g_mode_prev;           /* the scene running (g_mode as mode_start found it) */
extern Uint8 g_mode;                /* the scene to start, 0 while one runs */
extern Uint8 pause_sounds;          /* 1 while the pause holds the sounds (pause_update) */
extern Uint8 pause_end;             /* set to leave the pause; cleared each frame */
extern Uint8 DAT_8c174e34;
extern Uint8 DAT_8c174e38;          /* not 0: the three frame counters stand still */
extern Uint8 g_paused_q;            /* 1: paused (only list 6 is updated); more: frames until the pause */
extern Uint8 DAT_8c174e40;
extern Uint8 DAT_8c174e44;
extern Uint8 g_attract_q;           /* 1 while nobody plays (the attract) */
extern Uint8 DAT_8c174e4c;
extern Uint8 DAT_8c174e50;
extern Uint8 DAT_8c174e54;

Sint32 game_init(void);
Sint32 game_exit(void);
void mode_start(Sint32 (*handler)(void));
void pause_update(void);
void game_frame(void);
Sint32 mode_frame(void);

#endif

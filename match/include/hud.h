/* hud.h: a player's HUD (match/src/hud.c): the power gauge, the name and score, the lives and the chain
   counter on the player's side of the screen. A task on list 5 (hud_create), one a player. */
#ifndef HUD_H
#define HUD_H

#include "sdk.h"

/* a corner of a gauge cell's quad, as njDrawPolygon2DExSetData takes it */
typedef struct HudVtx {
    Float x, y;
    Float z;                        /* 1.0019 (the game's 0x3F803E42) */
    Uint32 col;                     /* ARGB */
} HudVtx;

/* the HUD's work (0x50C bytes) */
typedef struct Hud {
    Uint8 player;                   /* +0x00: whose it is (0 or 1) */
    Uint8 power;                    /* +0x01: the player's power (stage_state_q.power) as last drawn */
    Uint8 cells;                    /* +0x02: gauge cells to draw: the power in tens, rounded up */
    Uint8 full;                     /* +0x03: of them the full ones (the power in tens, rounded down) */
    Uint8 blink;                    /* +0x04: counts 0-127: the last, part-filled cell pulses by it */
    Uint8 chain_on;                 /* +0x05: 1 from the start: the chain counter is shown (sliding off at the end) */
    Uint8 chain_seen;               /* +0x06: the chain's kills (0-3) as last read */
    Uint8 chain_dark;               /* +0x07: the chain's colour as last read (1 when its bit 4 is clear) */
    Uint8 chain_n;                  /* +0x08: the kills shown (0-3) */
    Sint8 chain_time;               /* +0x09: counts down from 4 (62 at 3 kills) when the chain changes; -1 idle */
    Uint8 unk_0a[2];
    Float slide;                    /* +0x0C: how far the chain counter has slid out (0, then up to 100) */
    Float slide_speed;              /* +0x10: its speed, up by 0.25 to 1.5 */
    Float name_x, name_y, name_z;   /* +0x14: where the name and score go */
    Float lives_x, lives_y, lives_z; /* +0x20: where the lives go */
    HudVtx cell[12][4];             /* +0x2C: each gauge cell's quad (the corners' colours are set by the update) */
    Float line[12][5][2];           /* +0x32C: each cell's outline: five points */
} Hud;

void hud_create(Uint8 player);                  /* 8C08654C */
void hud_draw(void *work);                      /* 8C085B90 */
void hud_update(void *work);                    /* 8C0860BC */

#endif

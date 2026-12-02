/* player.h: the player's ship, as the routines of match/src/player.c read it (the draw, the pad to the direction
   byte, the ship's flags). The ship's own work is 0x134 bytes, a task on list 2 (player_create_q, 8C088294); the
   header is before it. player_update.c's routines read the same struct. */
#ifndef PLAYER_H
#define PLAYER_H

#include "sdk.h"

/* the ship's work, 0x134 bytes, a task on list 2 (player_create_q); the header is before it */
typedef struct Player {
    Uint8 flags0;                   /* +0x00: bit 0x01 no stick (player_input_q), 0x02 no buttons, 0x04 the ship is not
                                       drawn, 0x08 not part +0x9C, 0x20 not part +0xF4 unless timer, 0x10 not
                                       clamped to the screen (player_move); with flags1 bit 8 decides whether the ship
                                       can be hit (player_update_q) */
    Uint8 flags1;                   /* +0x01: the same bits as +0x00 (drawn with it); 0x40: player_input_q clears its
                                       two bits (0x10, 0x40) of the direction byte; 0x08 hit and not hittable, 0x04 set
                                       once it is in, 0x10 cleared at the end, 0x18 on at its start, 0x20 the roll's
                                       (player_fire_q), 0x01/0x02 set by the creation */
    Sint8 pl;                       /* +0x02: the player, 0 or 1 (player_draw_q reads it signed, as the game does) */
    Uint8 state;                    /* +0x03: 0 starting, 1 coming in (the angle), 2 flying, 3 out (a count to the next
                                       life), 4 not in the game (the ship is off the screen), 5 (player_draw_q) */
    Uint8 fire_wait;                /* +0x04: frames to the next shot (a shot makes it 6) */
    Uint8 fire_alt;                 /* +0x05: 1 after a shot's pair, the other pattern next */
    Uint8 side;                     /* +0x06: the player's colour (0 or 1): the ship's flag (8C0873C8, the glow); the
                                       shot's and effect's sides */
    Uint8 fire_req;                 /* +0x07: fire was pressed (set by the input, cleared by the firing) */
    Uint8 buttons;                  /* +0x08: bit 0 B1 went down in the last 2 frames, bit 1 B2 (player_input_q): 3 is
                                       both, which is the bomb */
    Uint8 b1_timer;                 /* +0x09: frames left of B1's window (2 at the press) */
    Uint8 b2_timer;                 /* +0x0A: frames left of B2's window */
    Uint8 b2_released;              /* +0x0B: set when B2's window ends: the next input sends 0x20 */
    Uint8 latch;                    /* +0x0C: set by a 0x20 or a 0x40 event; cleared when B2 is released (the stage's
                                       counters read it as "the ship fired") */
    Uint8 fired2;                   /* +0x0D: set as the firing starts */
    Uint8 motion_flags;             /* +0x0E: motion_step's flags (0) */
    Uint8 motion;                   /* +0x0F: the motion (the model's animation) given to model_draw_motion and motion_step; 1 */
    Uint8 timer;                    /* +0x10: counts down a frame; not 0 draws part +0xF4 even when flags0 says not */
    Uint8 fire_delay;               /* +0x11: counts down; a shot waits for it to reach 0 */
    Uint8 unk_12[2];
    Sint32 model;                   /* +0x14: bank << 16 | model: the ship's model */
    Uint16 blink;                   /* +0x18: frames of the start's blink (200 at creation, counting down; its bit 0
                                       toggles the marker and the ship's model part; clears bit 8 of flags1); the
                                       player's marker sprite fades in by it */
    Uint16 out_count;               /* +0x1A: frames out, in state 3 (60 to the next life or the end); 0 when it goes out */
    Uint16 angle;                   /* +0x1C: angle of the coming in (state 1: a sine of it) */
    Sint16 roll;                    /* +0x1E: a roll (the ship's spin) when not 0: +0x400 a frame; 0 when it ends */
    Sint32 unk_20;                  /* +0x20: the roll's offset (player_move), 0 when no roll */
    Sint32 unk_24;                  /* +0x24, +0x28: the roll's two values (player_move), 0x10000 and -0x10000 at creation */
    Sint32 unk_28;
    Sint32 unk_2c;                  /* +0x2C: the drift of the spin (player_move) */
    Sint32 rot_z;                   /* +0x30: the ship's roll (njRotateZ, in the path's view) */
    Float frame;                    /* +0x34: the motion's frame (motion_step) */
    Float speed;                    /* +0x38: 1.0 at creation */
    Float move_speed;               /* +0x3C: 0.5 at creation: the step of a move (player_move) */
    Float bank_in;                  /* +0x40: 0 to 1.55 a frame by 0.31 while a direction is held (0 when not): player_move;
                                       the shadow's size (player_shadow_draw reads it as the scale) */
    Uint8 counter;                  /* +0x44: counts 0 to 4, then 0 (while nonzero); 1 or 2: the ship has a point light
                                       (light_point, player_model_draw) */
    Uint8 unk_45[3];
    NJS_POINT3 gun_l;               /* +0x48: the place of the left shot's effect: x-1.25, y+1, z (player_update_q) */
    NJS_POINT3 gun_r;               /* +0x54: x+1.25, y+1, z */
    Float pos[3];                   /* +0x60: the ship's place (x, y, z) (the stage's ships, script.h's StageShip) */
    Float d_pos[2];                 /* +0x6C: its change this frame (x, y) */
    Float unk_74;                   /* +0x74: zeroed at creation */
    Float hit[2];                   /* +0x78, +0x7C: set by player_hit_set (the other ship's pair); zeroed each frame */
    Sint32 unk_80[3];               /* +0x80: zeros (cleared at creation and at the start) */
    Sint32 heading;                 /* +0x8C: the ship's angle in the flat view (njRotateZ): +0x2C + +0x20 (player_move) */
    Uint8 unk_90[0x0C];
    Uint8 part_a[2];                /* +0x9C: a part of the ship (FUN_8c08a5e4, its list of effects), 0x58 bytes with: */
    Uint8 mode;                     /* +0x9E: its byte +2: 0x60 or 0x50 (player_mode_set); bit 0x10 the second kind of
                                       shot; 0x73 set when a special starts (player_fire_q) */
    Uint8 unk_9f[5];
    Uint16 entry_wait;              /* +0xA4: 1 from the start; while it is not 0 the burst waits for the probe at the ship (FUN_8c08b1e4); 0: the ship bursts at once */
    Uint8 unk_a6[8];
    Uint8 unk_ae[0x2E];
    Float unk_dc[3];                /* +0xDC: 0, 0, 0.5 at creation (the sub-object's table) */
    Float bank;                     /* +0xE8: 5.25 * bank_in / 1.55 (the ship's tilt) */
    Uint32 flags_ec;                /* +0xEC: 0x81 at creation */
    Float *unk_f0;                  /* +0xF0: points at +0xDC */
    Uint8 part_b[0x40];             /* +0xF4: a second part (FUN_8c08a394, +0xF0 pointing at +0xDC); its byte +2 (+0xF6)
                                       is 1 or 2, with 8 for player 2 */
} Player;

/* the player's buttons, one bit each (the bits the direction byte and the buttons take) */
#define PLAYER_DIR_UP       0x01
#define PLAYER_DIR_DOWN     0x02
#define PLAYER_DIR_LEFT     0x04
#define PLAYER_DIR_RIGHT    0x08
#define PLAYER_B1           0x10
#define PLAYER_B2           0x20
#define PLAYER_BOMB         0x40

void player_draw_q(Player *p);                  /* 8C086F60: the ship's draw (task draw) */
void player_draw_path(Player *p);               /* 8C086D40: the ship in the stage path's view */
void player_draw_flat(Player *p);               /* 8C086ECC: the ship in the flat view (the stage camera's 0 or 1) */
void player_model_draw(Player *p);              /* 8C086B5C: the ship's model, glow, and its parts */
void player_shadow_draw(Player *p);             /* 8C086C78: the shadow under the ship */
void player_marker_draw(Player *p);             /* 8C086DF8: the player's marker sprite (1P or 2P) */
void player_clear_input(Uint32 pl);             /* 8C08705C: a player's direction and button state cleared */
void player_input_q(Player *p);                 /* 8C0870A8: the pad to the direction byte */
void player_effect_create(Uint32 pl);           /* 8C0872E8: the effect at the ship's place */
void player_mode_set(Player *p);                /* 8C0873C8: the side's flags (the ship's colour) */

void player_update_q(Player *p);                 /* 8C087A38: the ship's update (task update) */
void player_create_q(Sint32 pl);                /* 8C088294: makes the ship's task */

extern Uint8 player_dir_q[4];            /* 8C1E7E84: each player's direction byte, then its rising edges */

#endif

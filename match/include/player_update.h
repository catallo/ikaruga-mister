/* player_update.h: the player's ship (match/src/player_update.c: its creation, its update, its firing, the pair check
   of the two ships), its shot's draw (player_shot.c) and the hit effects of the ship and its shot (player_fx.c).
   NOTES.md, "Running it": the ship's shot, the sparks. The player's work is Player here, as far as these files
   learn it: match/include/player.h (the other module's) may be merged with it later. */
#ifndef PLAYER_UPDATE_H
#define PLAYER_UPDATE_H

#include "sdk.h"
#include "player.h"
#include "script.h"                     /* StageCam *DAT_8c1e7e90 (the camera's work), the stage's state */

/* the player's ship: its work is player.h's Player */

/* the shot's work, 0x64 bytes, a task on list 2 (shot_create_q); its draw is shot_draw_q (player_shot.c). The
   shot's update is 8C088874 and is not written here. */
typedef struct ShotWork {
    Uint8 unk_00;
    Uint8 kind;                         /* +0x01: its sprite (kind >> 1 & 3), 1 for the straight one */
    Sint8 pl;                           /* +0x02: its player */
    Uint8 visible;                      /* +0x03: drawn while nonzero (or +0x04) */
    Uint8 unk_04[8];
    Float pos[3];                       /* +0x0C: its place (x, y, z); y is lowered by speed a frame in the draw */
    Uint8 unk_18[4];
    Float speed;                        /* +0x1C */
    Uint8 unk_20[4];
    Uint16 sub_flags;                   /* +0x24: an object's flags (FUN_8c08a394 sets it up), see the draw */
    Uint8 side;                         /* +0x26: the player's side: the effect's kind */
    Uint8 hit;                          /* +0x27: 0 flying; else the shot has hit (bit 0x80: a kind of hit) */
    Sint8 unk_28;                       /* +0x28: below 1 the shot is drawn with its object */
    Uint8 unk_29[0x3B];
} ShotWork;

/* the hit effect's work, 0x24 bytes, a task on list 4 (hit_fx_create) */
typedef struct FxWork {
    Uint8 state;                        /* +0x00: a frame's count: 0 and 1 rise, 2 is the last (task_end at 3) */
    Uint8 unk_01[3];
    Float rise;                         /* +0x04: added to y each frame */
    Uint32 flags;                       /* +0x08: the sprite's flags */
    Uint32 sprite;                      /* +0x0C: the sprite's id (up by one at the second frame) */
    Float pos[3];                       /* +0x10: place */
    Float scale[2];                     /* +0x1C: the sprite's scale (x, y) */
} FxWork;

/* the ship's collision effect, 0x18 bytes, a task on list 4 (hit_spark_create): sparks at a place */
typedef struct SparkWork {
    Uint8 life;                         /* +0x00 */
    Uint8 unk_01[3];
    Float pos[3];                       /* +0x04 */
    Float timer;                        /* +0x10: counts down by 0.125 a frame; the burst at over 2.5 */
    Sint32 rnd;                         /* +0x14: a random number, renewed each frame while the seed flag is set */
} SparkWork;

/* the ships, by player: 4-byte pointers to the work (DAT_8c1e7e88, the ship of player 0 is at +0) */
extern Player *ships_q[2];

/* player_update.c */
void player_fire_q(Player *w);                      /* 8C08742C: the ship's shots */
void player_home(Player *w);                        /* 8C087A00 */
void player_move(Player *w);                        /* 8C0877B4: the ship in flight (the update's movement) */
void player_pair_q(void);                               /* 8C087F00: the two ships' distance and their hit values */
void player_pair_create(void);                          /* 8C088004: its task (list 5) */
void player_hit_set(Uint8 pl, Float a, Float b);        /* 8C0884A8 */

/* player_fx.c */
void hit_fx_update(FxWork *w);                          /* 8C088520 */
void hit_fx_draw(FxWork *w);                            /* 8C0884C0 */
void hit_fx_create(Uint32 kind, Float *pos, Sint8 big, Sint8 more);     /* 8C088564 */
void hit_spark_update(SparkWork *w);                    /* 8C0880C0 */
void hit_spark_draw(SparkWork *w);                      /* 8C08802C */
void hit_spark_create(Uint32 pl);                       /* 8C088178 */
void ship_burst(Player *w);                         /* 8C088228 */

/* player_shot.c */
void shot_draw_q(ShotWork *w);                          /* 8C088664 */

#endif

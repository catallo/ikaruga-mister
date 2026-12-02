/* serpent.h: stage 1's boss approach (match/src/serpent.c): a group task (list 4) that moves two paths' places along
   and makes two serpents, each a 0xE4-byte task of segments that comes in along the boss path (boss_path_point),
   swings out, follows its path and ends in a burst of bullets when it is shot. A group's count is the serpents it
   has left to make (boss_pose_timer_make makes the next ones); the group ends when it is 0 or the stage is past 7500. */
#ifndef SERPENT_H
#define SERPENT_H

#include "sdk.h"
#include "collide.h"
#include "model.h"

struct Serpent;

/* the group's work: 0x1C bytes after the task header (serpent_group_create) */
typedef struct SerpentGroup {
    struct Serpent *serpent[2];     /* +0x00: the two it made */
    Uint8 state;                    /* +0x08: 0 waits 302 frames, 1 moves the paths along */
    Uint8 count;                    /* +0x09: 4 at creation; a serpent that ends takes one off; 0 ends the group */
    Uint16 timer;                   /* +0x0A */
    Float t[2];                     /* +0x0C: each serpent's place on the path (0 to 1, wraps); 0, then 0.5 at creation */
    Float travel;                   /* +0x14: how far the paths have moved (the timers wait for it) */
    Float speed;                    /* +0x18: up by 1.25e-5 a frame to 0.00125 */
} SerpentGroup;

/* a serpent's work: 0xE4 bytes after the task header (serpent_create) */
typedef struct Serpent {
    Uint8 hit;                      /* +0x00: set when it is shot to the end (by the game's hit routines) */
    Uint8 count;                    /* +0x01: its segments, 8 or 12 */
    Uint8 state;                    /* +0x02: 0 starts, 1 swings in, 2 settles, 3 follows its path, 4 until it is hit */
    Uint8 unk_03;
    Uint8 arrived;                  /* +0x04: 1 once the swing in is done */
    Uint8 sound;                    /* +0x05: 1: play the sound 0x102 once (set by the segments' routines) */
    Uint8 kind;                     /* +0x06: which of the group's two paths it follows (0 or 1) */
    Uint8 mode;                     /* +0x07: 0 the first form (8 segments), else the second (12) */
    SerpentGroup *group;            /* +0x08 */
    Float pos[3];                   /* +0x0C */
    Float vel[3];                   /* +0x18: its last step */
    Sint32 ang[3];                  /* +0x24: its angles (y: turned by its sideways speed) */
    Float frame;                    /* +0x30: its motion's frame (motion_step) */
    HitObj hit_obj;                 /* +0x34: its hit object (team 0x35 or 0x36, 120 hit points) */
    Sint32 timer;                   /* +0x74: the swing's angle, up to 0x8000 */
    Float from[3];                  /* +0x78: where the swing starts */
    Float to[3];                    /* +0x84: where it ends */
    Sint32 phase;                   /* +0x90: 0 (the swing's angle of boss_swing_move: not set here) */
    Uint8 unk_94[0x0C];
    ModelNode *nodes;               /* +0xA0: model_nodes_open(0x20000), the node hooks of boss_swing_move and boss_swing_rot */
    Uint8 unk_a4[0x40];             /* +0xA4: the segments' places (FUN_8c097f84) */
} Serpent;

/* a row of the table of a serpent's segments (16 bytes) */
typedef struct SerpentRow {
    Uint32 unk_00[3];
    Uint32 w;                       /* +0x0C: handed to the segment's maker */
} SerpentRow;

void serpent_update(void *work);
Serpent *serpent_create(SerpentGroup *g, Sint8 kind, Sint8 mode);
void serpent_group_update(void *work);
SerpentGroup *serpent_group_create(void);

#endif

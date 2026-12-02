/* stage_enemy.h: stage 1's enemies (match/src/stage_enemy.c): a task made from a stage record (enemy_spawn) with its place
   and speed, one of three kinds (its update in enemy_kind0/1/2), drawn by enemy_draw; enemy_update runs its kind
   and ends it when the kind says so. */
#ifndef STAGE_ENEMY_H
#define STAGE_ENEMY_H

#include "sdk.h"

/* the end of a stage record: the numbers its kinds read (enemy_spawn's record + 0x38; pod_spawn's too) */
typedef struct EnemyTail {
    Uint8 unk_00;
    Uint8 kind;                     /* +0x01: the kind (0 to 2): its update and its init (the tables) */
    Uint8 count;                    /* +0x02: kind 1's length of its stay (times 16); kind 2's start phase (times 256);
                                       a pod's choice of the two tasks (0: the first) */
    Uint8 step;                     /* +0x03: kind 2's phase step (times 16); a pod's: it fires when not 0 */
    Uint8 delay;                    /* +0x04: a pod's frame to fire at */
    Uint8 unk_05;
    Uint8 flag6;                    /* +0x06: kind 0's fire condition */
    Uint8 flag7;                    /* +0x07: kind 2's side */
} EnemyTail;

/* the path of a stage record: its speed (+0x18) and kind 2's x amplitude and offset (+0x24, +0x28) */
typedef struct EnemyPath {
    NJS_POINT3 vel;
    Float amp;
    Float off;
} EnemyPath;

/* the stage record an enemy or a pod is made from (enemy_spawn's, pod_spawn's argument): 0x40 bytes */
typedef struct EnemyRec {
    Uint8 unk_00[0x18];
    EnemyPath path;                 /* +0x18 */
    Uint8 unk_2C[0x0C];
    EnemyTail tail;                 /* +0x38 */
} EnemyRec;

/* the enemy's extra data: 0x20 bytes after its work (its pointer at +0x90) */
typedef struct EnemyExtra {
    Uint8 done;                     /* +0x00: kind 1: its first motion has ended */
    Uint8 unk_01;
    Uint16 count;                   /* +0x02: frames of the kind's step */
    Uint32 phase;                   /* +0x04: kind 2's phase (angle) */
    EnemyTail *tail;                /* +0x08: the record's end */
    EnemyPath *path;                /* +0x0C: the record's speed (kind 2 reads its path from it) */
    Float speed;                    /* +0x10: kind 0's x speed to add */
} EnemyExtra;

/* an enemy's work: 0x94 bytes after the task header, then its extra data (enemy_spawn) */
typedef struct Enemy {
    Uint8 done;                     /* +0x00: the draw's result (obj_model_draw_motion) */
    Uint8 unk_01;
    Uint8 unk_02;
    Uint8 unk_03;
    NJS_POINT3 pos;                 /* +0x04 */
    NJS_POINT3 vel;                 /* +0x10 */
    Sint32 ax;                      /* +0x1C: the draw's angle about x (+0x4000) */
    Sint32 ay;                      /* +0x20 */
    Sint32 az;                      /* +0x24 */
    Uint8 ev[0x10];                 /* +0x28: the stage event (stage_bar_set): start +0x30, end +0x32, section +0x34 */
    Uint8 unk_38[0x30];             /* +0x38 */
    Uint8 fx;                       /* +0x68: set when a bolt was fired (the draw clears it) */
    Uint8 mflags;                   /* +0x69: motion_step's flags (1) */
    Uint8 state;                    /* +0x6A: kind 1's state */
    Uint8 motion;                   /* +0x6B */
    Float frame;                    /* +0x6C */
    Float scale;                    /* +0x70: 1.0 */
    NJS_POINT3 gun;                 /* +0x74: where a bolt is fired from */
    NJS_POINT3 pt;                  /* +0x80 */
    Sint32 (*kind_update)(void *);  /* +0x8C: the kind's update (PTR table by the record's kind) */
    EnemyExtra *extra;              /* +0x90 */
    Uint8 extra_data[0x20];         /* +0x94 */
} Enemy;

void enemy_update(void *work);
void enemy_draw(void *work);
Enemy *enemy_create(EnemyRec *rec, Uint32 extra);
Enemy *enemy_spawn(EnemyRec *rec);
Sint32 enemy_kind0(void *work);
Sint32 enemy_kind1(void *work);
Sint32 enemy_kind2(void *work);
void enemy_kind0_init(void *work);
void enemy_kind1_init(void *work);
void enemy_kind2_init(void *work);

/* a pod: a task made from a stage record by pod_spawn (a family A or B part (part.h)), which
   flies by its speed and aims a shot at a ship; its step is pod_update_a or pod_update_b */
typedef struct PodExtra {
    Uint8 phase;                    /* +0x00: 0 waits 20 frames, 1 speeds up by speed */
    Uint8 kind;                     /* +0x01: the record's kind: 1 turns to 2 when the side of its speed changes */
    Uint8 side;                     /* +0x02: its speed's side (x above 0) */
    Uint8 fire;                     /* +0x03: it fires at fire_at */
    Uint16 count;                   /* +0x04: frames */
    Uint16 fire_at;                 /* +0x06 */
    Float speed;                    /* +0x08: the record's +0x24 */
} PodExtra;

typedef struct Pod {
    Uint8 done;                     /* +0x00: the draw's result */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04 */
    NJS_POINT3 vel;                 /* +0x10 */
    Sint32 ax;                      /* +0x1C */
    Sint32 ay;                      /* +0x20 */
    Sint32 az;                      /* +0x24 */
    Uint8 ev[0x10];                 /* +0x28: the stage event; the byte +0x2A: bit 0 picks the shot's sprite */
    Uint8 unk_38[0x3C];             /* +0x38 */
    Sint32 (*step)(struct Pod *);   /* +0x74: pod_update_a or pod_update_b */
    PodExtra *extra;                /* +0x78 */
    PodExtra data;                  /* +0x7C */
} Pod;

Sint32 pod_step(Pod *w, PodExtra *x);
Sint32 pod_update_a(Pod *w);
Sint32 pod_update_b(Pod *w);
Pod *pod_spawn(EnemyRec *rec);

#endif

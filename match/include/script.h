/* script.h: the stage's state, the stage script engine and the stage task (match/src/script.c); also the chain
   and the power gauge, whose counters are in the same state. NOTES.md, "Stage scripts". */
#ifndef SCRIPT_H
#define SCRIPT_H

#include "sdk.h"
#include "path.h"

/* a ship's work, as far as this file reads it (the player's own file has it all) */
typedef struct StageShip {
    Uint8 unk_00[3];
    Uint8 state;                    /* 4: out of the game (both 4: the continue screen) */
    Uint8 unk_04[0x5C];
    NJS_POINT3 pos;                 /* +0x60 */
} StageShip;

/* the camera task's work (stage_cam_create_q), as far as this file writes it: the stage task copies the
   script's camera numbers into it each frame */
typedef struct StageCam {
    Uint8 on;                       /* stage_begin_q sets it to 1 */
    Uint8 unk_01[3];
    Sint32 unk_04;                  /* from stage.cam_unk_13c */
    Sint32 dist;                    /* from stage.cam_dist (a float there) */
    Uint8 unk_0c[0x68];
    Float pos[3];                   /* +0x74: from stage.cam_pos_add */
    Sint32 ang[4];                  /* +0x80: the path's angles and fourth number, plus stage.cam_ang_add */
    Sint32 unk_90;                  /* from stage.cam_unk_138 */
    Float unk_94;                   /* from stage.cam_unk_134 */
} StageCam;

/* the stage's state (8C1E7D24, 0x160 bytes) */
typedef struct StageState {
    Uint8 power[2];                 /* +0x00 each player's power gauge, 0-120 (10 a stock of the release) */
    Uint8 unk_02[8];
    Uint8 chain[2];                 /* +0x0A each player's chain: the colour (1, 2) << 4 | kills of it (0-3) */
    Uint8 rotate[2];                /* +0x0C player_rotate_q */
    Uint8 unk_0e[6];
    Uint8 next_mode;                /* +0x14 stage_next_mode: the scene after the stage (script op 0x07) */
    Uint8 section;                  /* +0x15 counted by script op 0x06 */
    Uint8 waits;                    /* +0x16 counted by script op 0x03; op 0x06 clears it */
    Uint8 unk_17;
    Uint8 unk_18;                   /* set to 1 when a player joins while DAT_8c174e4c is 3 */
    Uint8 unk_19[9];
    Uint8 continues;                /* +0x22 the continue screen's count, 9 down to 0 */
    Uint8 continue_timer;           /* +0x23 frames of the count, 127 down */
    Uint8 unk_24[2];
    /* +0x26: 20 flags, cleared as the stage begins. [0]: events running (op 0x02 counts it up, op 0x03 waits for
       it to be 0); the camera moves of ops 0x14 and 0x18 hold one of them while they run (op 0x04 waits for
       one). [1]: (+0x27) the game is being played; [2] (+0x28): no joining; [3] (+0x29): no pause and no
       continue screen; [6] (+0x2C): cleared each frame by the stage task; [7] (+0x2D): the gauge is held */
    Uint8 flags[20];
    Uint16 chain_count[2];          /* +0x3A each player's chain (sets of three) */
    Uint8 unk_3e[2];
    Float pos;                      /* +0x40 stage_pos: where the stage is; the "at P" ops wait for it */
    Float speed;                    /* +0x44 added to pos each frame; goes to speed_to by accel */
    Float speed_to;                 /* +0x48 */
    Float accel;                    /* +0x4C */
    Uint8 unk_50, unk_51, unk_52, unk_53;
    Sint32 unk_54;
    Sint32 unk_58;
    Uint8 unk_5c[2];
    Uint16 chains[2];               /* +0x5E each player's chains made (counted with chain_count) */
    Uint16 chain_max[2];            /* +0x62 each player's longest chain */
    Uint8 unk_66[0xB2];
    Float cam_pos_add[3];           /* +0x118 the camera's position numbers (8C1E7E3C-44: set by the scripts) */
    Sint32 cam_ang_add[4];          /* +0x124 added to the path's angles (8C1E7E48-54: scripts, op 0x18) */
    Float cam_unk_134;              /* +0x134 (8C1E7E58: scripts, op 0x14) */
    Sint32 cam_unk_138;             /* +0x138 (8C1E7E5C) */
    Sint32 cam_unk_13c;             /* +0x13C (8C1E7E60) */
    Float cam_dist;                 /* +0x140 (8C1E7E64) */
    Angle path_ang[3];              /* +0x144 the stage path at pos: its angles, */
    Sint32 path_extra;              /* +0x150 its fourth number */
    NJS_POINT3 path_pos;            /* +0x154 and its position (stage_cam_create_q is given it) */
} StageState;

/* the stage task's work (stage_begin_q) */
typedef struct StageTask {
    Uint8 state;                    /* 0 while stage_begin_q makes the stage, then 1 */
    Uint8 pad[3];
    Sint32 *pc;                     /* the script: the instruction being run */
    Path *path;                     /* the stage's path (script op 0x01) */
    Sint32 frames;                  /* in the attract: frames of the demo */
} StageTask;

/* a stop of the stage's scroll (script op 0x1A) */
typedef struct StageBrake {
    Float at;                       /* where to begin to slow down */
    Float accel;
    Float to;                       /* where the stage stops */
} StageBrake;

/* the chain's bonus shown where the third kill was */
typedef struct ChainPopup {
    Float x, y, z;                  /* the place; from the first frame on, on the screen */
    Float sx, sy;                   /* 0.5 (not read) */
    Uint8 glow;                     /* +0x14: the glow's alpha, 0xFF down by 16 a frame */
    Uint8 alpha;                    /* +0x15: 0xFF, down by 32 a frame after 32 frames; at 32 the task ends */
    Uint8 frames;                   /* +0x16 */
    Uint8 state;                    /* +0x17: 0 the first frame, then 1 */
    Uint8 digits;                   /* +0x18: characters in text */
    Uint8 pad[3];
    Uint32 sprite;                  /* +0x1C: the "chain n" sprite (0x11301-0x11308, 0x1130F: max) */
    Float dx;                       /* +0x20: its place across, from x */
    Float dx2;                      /* +0x24: the "chain" word's (sprite 0x1130A) */
    Float text_dx;                  /* +0x28: the bonus's */
    char text[12];                  /* +0x2C: the bonus */
    Float scale;                    /* +0x38: the max sprite's, 1 down to 0.825 */
} ChainPopup;

typedef Sint32 (*ScriptOp)(StageTask *w);

extern StageState stage_state_q;
extern ScriptOp script_ops[27];
extern Uint8 DAT_8c1e7d20;          /* scene 11: which players play (bits 0, 1) */
extern StageShip *DAT_8c1e7e88[2];  /* the two ships (stage_begin_q clears them; player_create_q sets them) */
extern StageCam *DAT_8c1e7e90;      /* the camera's work */

void chain_popup_draw(ChainPopup *p);
void chain_popup_update(ChainPopup *p);
void chain_popup_create(Sint32 pl, NJS_POINT3 *pos);
void chain_add(Uint8 pl, Uint8 colour, NJS_POINT3 *pos);
void chain_reset(Uint8 pl);
void power_add(Uint8 pl, Uint8 n);
void power_sub(Uint8 pl, Uint8 n);
Sint32 script_op00(StageTask *w);
Sint32 script_op01(StageTask *w);
Sint32 script_op02(StageTask *w);
Sint32 script_op03(StageTask *w);
Sint32 script_op04(StageTask *w);
Sint32 script_op05(StageTask *w);
Sint32 script_op06(StageTask *w);
Sint32 script_op07(StageTask *w);
Sint32 script_op08(StageTask *w);
Sint32 script_op09(StageTask *w);
Sint32 script_op0a(StageTask *w);
Sint32 script_op0b(StageTask *w);
Sint32 script_op0c(StageTask *w);
Sint32 script_op0d(StageTask *w);
Sint32 script_op0e(StageTask *w);
Sint32 script_op0f(StageTask *w);
Sint32 script_op10(StageTask *w);
Sint32 script_op11(StageTask *w);
Sint32 script_op12(StageTask *w);
Sint32 script_op13(StageTask *w);
Sint32 script_op14(StageTask *w);
Sint32 script_op15(StageTask *w);
Sint32 script_op16(StageTask *w);
Sint32 script_op17(StageTask *w);
Sint32 script_op18(StageTask *w);
Sint32 script_op19(StageTask *w);
void stage_brake_update(StageBrake *b);
StageBrake *stage_brake_create(Float to, Float accel);
Sint32 script_op1a(StageTask *w);
void script_run(StageTask *w);
Sint32 stage_join(Sint32 pl);
void stage_join_both(void);
void stage_continue_voice(void);
void stage_task_draw(StageTask *w);
void stage_task_update(StageTask *w);
void stage_task_end(StageTask *w);
void stage_begin_q(Sint32 *script);

#endif

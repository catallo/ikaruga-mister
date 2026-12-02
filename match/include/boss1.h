/* boss1.h: the first stage's boss (match/src/boss1.c): one task on list 3 (work 0x2D0) with three hit parts (the
   body, a left arm and a right arm drawn as a model with nodes), a state machine of 0x1B states in boss1_update,
   its draw boss1_draw, and the arm-shot spawns. The stage script makes it (boss1_create). */
#ifndef BOSS1_H
#define BOSS1_H

#include "sdk.h"
#include "collide.h"
#include "model.h"

/* the boss's work: 0x2D0 bytes after the task header (boss1_create) */
typedef struct Boss1 {
    Uint8 state;                    /* +0x00: the state machine's (boss1_update) */
    Uint8 motion;                   /* +0x01: the body's motion number (motion_step, list 0x30000) */
    Sint8 motion_flags;             /* +0x02: motion_step's flags (1: held at its end) */
    Uint8 motion_done;              /* +0x03: motion_step's answer: 1 when the motion ended this frame */
    Uint8 hide;                     /* +0x04: not 0: the body's hit part is not put in the hit list */
    Uint8 arm_a;                    /* +0x05: a flag the first arm shot reads (set to 0x40 or 0x80, bit 0 by boss1_fire) */
    Uint8 arm_b;                    /* +0x06: the same for the second */
    Uint8 unk_07;
    Uint16 fire_time;               /* +0x08: frames since the fire pattern began (boss1_fire) */
    Uint16 fire_gap;                /* +0x0A: frames to wait for the next shot */
    Uint8 fire_count;               /* +0x0C: shots made (its bit 0 chooses the arm) */
    Uint8 sub;                      /* +0x0D: the substate of boss1_phase */
    Uint8 count_a;                  /* +0x0E: a counter of boss1_phase (volleys) */
    Uint8 count_b;                  /* +0x0F: a counter of boss1_phase (spins) */
    Sint8 snd_a;                    /* +0x10: a sound port (-1: none) */
    Sint8 snd_b;                    /* +0x11: a sound port (-1: none) */
    Uint16 timer;                   /* +0x12: frames in the state */
    Float step;                     /* +0x14: the body's motion step */
    Float frame;                    /* +0x18: the body's motion frame */
    Float step2;                    /* +0x1C: the second motion's step */
    Float frame2;                   /* +0x20: the second motion's frame (the arms') */
    Float pos[3];                   /* +0x24: its place */
    Float unk_30[3];                /* +0x30: 0 at creation */
    Sint32 rot[3];                  /* +0x3C: its angles */
    Float aim[3];                   /* +0x48: a point turned by boss1_sweep */
    HitObj hit_body;                /* +0x54: the body's hit object (obj_make: team 0x35) */
    Float save_pos[3];              /* +0x94: its place when the folding began (state 0x12) */
    Sint32 save_rot[3];             /* +0xA0 */
    Uint8 unk_ac;                   /* +0xAC: the left arm's motion is drawn */
    Uint8 unk_ad;                   /* +0xAD: 1 until it is hurt */
    Uint8 pad_ae[2];
    Sint32 aim_rand;                /* +0xB0: rand16: the aim of the sweep */
    Sint32 aim_step;                /* +0xB4: 0 to 0x100, up by 0x10 */
    Sint32 aim_ang;                 /* +0xB8: the angle aim_turn_to turns */
    HitObj hit_arm;                 /* +0xBC: the arm's hit object (team 0x35) */
    Uint8 spin_stop;                /* +0xFC: the stop byte of spin_create's sprites */
    Uint8 unk_fd;                   /* +0xFD */
    Uint8 unk_fe;                   /* +0xFE: the matrix at +0x208 is drawn */
    Uint8 unk_ff;                   /* +0xFF */
    Float glow_a;                   /* +0x100 */
    Float glow_b;                   /* +0x104 */
    Float point[3];                 /* +0x108: a point turned by boss1_point */
    Float wave[3];                  /* +0x114: where the wave goes off */
    Float glow_c;                   /* +0x120 */
    Uint32 glow_id;                 /* +0x124: a sprite id */
    Uint8 glow_alpha;               /* +0x128 */
    Uint8 pad_129[3];
    Float glow_scale;               /* +0x12C */
    HitObj hit_core;                /* +0x130: the core's hit object (team 0x36) */
    Uint8 flash;                    /* +0x170 */
    Uint8 flash_kind;               /* +0x171 */
    Uint8 flash_kind2;              /* +0x172 */
    Uint8 pad_173;
    Float flash_scale;              /* +0x174 */
    Float flash2;                   /* +0x178 */
    ModelNode *nodes;               /* +0x17C: model_nodes_open(0x30000) */
    Sint32 angle;                   /* +0x180: the sweep's angle */
    Sint32 angle_step;              /* +0x184 */
    Float m_body[16];               /* +0x188: the body's matrix (njGetMatrix) */
    Float m_1c8[16];                /* +0x1C8 */
    Float m_core[16];               /* +0x208: the core's matrix */
    Float m_248[16];                /* +0x248: spin_create's matrix (the boss1_spin_b's) */
    Float m_288[16];                /* +0x288: spin_create's matrix (boss1_spin_a's) */
    Uint8 unk_2c8;                  /* +0x2C8 */
    Uint8 unk_2c9;                  /* +0x2C9 */
    Uint8 pad_2ca[2];
    Float fall;                     /* +0x2CC: the speed it falls at the end */
} Boss1;

/* the first stage's boss's arm shot (8C09C2A4's task, work 0x94; its update is another file's) */
typedef struct Boss1Arm {
    Uint8 pad_00[8];                /* +0x01: the model draw's result (obj_model_draw) is kept */
    Float pos2[3];                  /* +0x08: a second place (the shadow's) */
    Sint32 rot[3];                  /* +0x14: its angles */
    Uint8 pad_20[4];
    Float pos[3];                   /* +0x24: its place */
    Uint8 pad_30[0x24];
    HitObj hit;                     /* +0x54 */
} Boss1Arm;

void boss1_draw_core(Boss1 *b);
void boss1_draw(void *work);
void boss1_sweep(Boss1 *b);
void boss1_point(Boss1 *b);
void boss1_wobble(Boss1 *b);
void boss1_arms(Boss1 *b, Uint8 a, Uint8 c);
void boss1_spin_a(Boss1 *b, Uint8 flag);
void boss1_hurt(Boss1 *b);
Uint32 boss1_phase(Boss1 *b);
void boss1_fire(Boss1 *b, Uint16 start);
void boss1_spin_b(Boss1 *b);
void boss1_update(void *work);
void boss1_node_hit(Boss1 *b);
void boss1_create(void);
void boss1_arm_draw(void *work);

/* the model hooks and the arm's part (match/src/boss1_node.c) */
void boss1_node_save_arm(Boss1 *b);
void boss1_node_save_core(Boss1 *b);
void boss1_node_hide_arm(Boss1 *b);
void boss1_node_hide_core(Boss1 *b);
void boss1_draw_arm(Boss1 *b);

#endif

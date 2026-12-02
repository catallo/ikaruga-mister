/* wheel_update.h: the boss wheel's update (match/src/wheel_update.c). The wheel is the task made by wheel_make (work 0x7BC,
   list 1; boss_wheel.h names its fields that boss_wheel_draw and boss_wheel_steps read). WheelWork names the fields this
   update uses, laid as BossWheel is. */
#ifndef WHEEL_UPDATE_H
#define WHEEL_UPDATE_H

#include "sdk.h"
#include "area.h"
#include "boss_wheel.h"
#include "homer.h"

/* the wheel's work, with its task header before it */
typedef struct WheelWork {
    BossCore *core;                 /* +0x00: the core it turns round */
    Sint8 port;                     /* +0x04: the sound port of its hum (snd_midi_play 0x109), -1 for none */
    Uint8 state;                    /* +0x05: the update's state (0 to 11) */
    Uint8 mode;                     /* +0x06: what the 16 points fire: 0 nothing, 1 pellets, 2 homing shots */
    Uint8 life;                     /* +0x07: 12 at state 5; the update goes on to state 8 when it is 0 */
    Uint8 flag_08;                  /* +0x08: state 10: the turn has come to a stop place */
    Uint8 boxes_on;                 /* +0x09: set to 1 at state 1: the arms' areas are put in the probe list */
    Uint8 hit_on;                   /* +0x0A: the hit object's flag (boss_hit_update ends it when 0) */
    Uint8 step_state;               /* +0x0B: the state of boss_wheel_steps */
    Uint8 step_count;               /* +0x0C: its count */
    Uint8 flag_0d;                  /* +0x0D: 0 at state 5, 1 when the core's flag 0x25 is set */
    Uint8 glow_made;                /* +0x0E: state 4: the glow at 0x8A00 is made */
    Uint8 pad_0f;
    Uint16 rot[2];                  /* +0x10, +0x12: the two aimed shots' counts (0 to 23 each; the steps' timer is at +0x12) */
    Uint16 count;                   /* +0x14: the shots made (state 2: 0x30 ends it) */
    Uint8 pad_16[2];
    Sint32 turn;                    /* +0x18: the wheel's turn */
    Sint32 turn_speed;              /* +0x1C: its change a frame */
    Sint32 angle;                   /* +0x20: the wheel's angle */
    Sint32 angle_speed;             /* +0x24: its change a frame */
    Uint16 wait;                    /* +0x28: the frames of the state */
    Uint16 sparks;                  /* +0x2A: the frames since the points began to fire */
    NJS_POINT3 pos;                 /* +0x2C: its place */
    Uint8 pad_38[0x40];             /* +0x38: its hit object */
    NJS_POINT3 pts[16];             /* +0x78: the ring's points */
    Homer *shots[16];               /* +0x138: the last homing shot of each point (0 when it has ended) */
    Sint32 speed_goal;              /* +0x178: the turn speed state 6 goes to */
    Float rate;                     /* +0x17C: the fire's speed in state 2 of the mode (0.75 at 0x80) */
    Uint8 phase;                    /* +0x180: 0, 1 the arms fall, 2 they fall on, 3 and over they are gone */
    Uint8 pad_181;
    Uint16 phase_t;                 /* +0x182: the frames of the arms' fall */
    Uint8 lit[5];                   /* +0x184: an arm's flag */
    Uint8 pad_189[3];
    Float rad[5];                   /* +0x18C: the arms' radii */
    Float ang[5];                   /* +0x1A0: the arms' turns */
    NJS_POINT3 arm[5];              /* +0x1B4: the arms' points (njCalcPointEx at the radius) */
    Float yoff[5];                  /* +0x1F0: the arms' offsets */
    Float fall;                     /* +0x204: the arms' fall speed */
    ModelNode *nodes[5];            /* +0x208: the arms' model nodes */
    Float src[5][14];               /* +0x21C: each arm's box points (7 pairs) */
    Area areas[5];                  /* +0x334: each arm's area */
    void *watch;                    /* +0x3AC: wheel_watch_make's task */
    Uint8 flag_3b0;                 /* +0x3B0: 1 from state 6's 0x80th frame */
    Uint8 mat_on;                   /* +0x3B1: the draw gets the points' matrices */
    Uint8 pad_3b2[2];
    Float scale;                    /* +0x3B4: grows by 0.04375 in state 6 */
    Float spark_rate;               /* +0x3B8: up to 0.02 by 0.000125 */
} WheelWork;

void wheel_update(void *work);                  /* 8C0BA398: the wheel's update */
void boss_wheel_aim(BossWheel *w);              /* 8C0B97D0: the wheel's aimed shots (match/src/boss_wheel_aim.c) */

#endif

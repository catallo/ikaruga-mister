/* fig8_core_update.h: the figure-eight's core, as its update uses its work (match/src/fig8_core_update.c). The core is made
   when the controller ends (fig8_core_make, fig8_core.c: task update 8C0CB290, draw fig8_core_draw, list 3, work 0x168). Its
   hit points are 0xFFFF: it cannot be destroyed. Fig8Core (fig8_core.h) is the same work, seen from its make and draw. */
#ifndef FIG8_CORE_UPDATE_H
#define FIG8_CORE_UPDATE_H

#include "sdk.h"
#include "homer.h"

typedef struct Fig8CoreWork {
    Uint8 state;                    /* +0x00: 0 set up, 1 wait, 2 and 3 arrive, 4 spins, 5 and 6 rings, 7 arms, 8 timed, 9 to 12 the end */
    Sint8 port_music;               /* +0x01: the sound port of 0x100 (-1 none): panned to the core's place */
    Sint8 port_a;                   /* +0x02: the sound port of 0x104 (-1 none) */
    Sint8 port_b;                   /* +0x03: the sound port of 0x105 (-1 none) */
    Uint8 team;                     /* +0x04: team_setting: 2, 1 or 0 by the setting; up by one (to 3) each time the level goes up */
    Uint8 timer_start;              /* +0x05: boss_timer_create's start */
    Uint8 timer_end;                /* +0x06: boss_timer_create's end: set when the time has run out */
    Uint8 glow;                     /* +0x07: its glow is drawn */
    Uint8 glow_alpha;               /* +0x08: the glow's alpha */
    Uint8 glow_frames;              /* +0x09: frames the glow has been drawn (its sprite id is set on its even ones) */
    Uint8 unk_0a[2];
    Sint32 glow_id;                 /* +0x0C: the glow's sprite id */
    Float glow_size;                /* +0x10: the glow's size */
    Uint8 spin_stop;                /* +0x14: the spins' stop byte (0 at set up, 1 at the rings) */
    Uint8 unk_15[3];
    Float spin_offset;              /* +0x18: the spins' offset (up 0.0875 a frame) */
    Float spin_decay;               /* +0x1C: the spins' decay (up to 0.02) */
    Float glow_scale;               /* +0x20: the second glow's size */
    Float matrix[16];               /* +0x24: the matrix the draw saves */
    Uint16 frame;                   /* +0x64: frames in the state */
    Uint8 unk_66[2];
    Float x, y, z;                  /* +0x68, +0x6C, +0x70: its place */
    Sint32 angle_x, angle_y, angle_z; /* +0x74, +0x78, +0x7C: its turns (y down 0x40 a frame) */
    Float blend;                    /* +0x80: the angle of a blend of two places (cos: 0 to 32768) */
    Uint8 no_models;                /* +0x84: its two side models are not drawn (from state 11) */
    Uint8 hit_on;                   /* +0x85: its hit object is listed (cleared at the end of state 8) */
    Uint8 unk_86[0x1A];
    Uint8 burst_phase;              /* +0xA0: fig8_burst_step's phase (2 when it is done) */
    Uint8 unk_a1[0x0B];
    Uint8 arms_phase;               /* +0xAC: fig8_arms_step's phase (cleared at the rings) */
    Uint8 arms_side;                /* +0xAD: fig8_arms_step's random side: which way the turn goes */
    Uint8 unk_ae[0x0A];
    Sint32 turn;                    /* +0xB8: the turn of the shots' ring a frame (up and down by one, to 0x1C0) */
    Uint8 shots_on;                 /* +0xBC: the homing shots are fired */
    Uint8 shot_count;               /* +0xBD: how many shots a ring (4 or 6 by the setting) */
    Uint16 shot_frame;              /* +0xBE: frames the shots have been fired (a ring every five) */
    Sint32 shot_angle;              /* +0xC0: the ring's angle (turns a frame by turn) */
    Sint32 shot_step;               /* +0xC4: the angle between shots */
    Homer *shot[6];                 /* +0xC8: the last ring's shots */
    Uint8 firing;                   /* +0xE0: the ring bolts are fired */
    Uint8 fired;                    /* +0xE1: the bolts fired (bit 0: which kind) */
    Uint16 gap;                     /* +0xE2: frames since the last bolt */
    Sint32 fire_angle;              /* +0xE4: the bolts' angle (rand16 at set up, up by random steps) */
    Float frame_a, frame_b, frame_c; /* +0xE8: the frames of the three models */
    Float from[3];                  /* +0xF4: the place a move begins from */
    Float to[3];                    /* +0x100: the place it goes to */
    Sint32 from_angle;              /* +0x10C: the turn it begins from */
    Sint32 to_angle;                /* +0x110: the turn it goes to */
    Uint16 ring_gap;                /* +0x114: frames between the end's rings (6 to 12) */
    Uint8 unk_116[2];
    Float ring_speed;               /* +0x118: the end's rings' speed (3.75, down 0.375 a ring) */
    Float view[3];                  /* +0x11C: its place in the view (njCalcPointEx) */
    Uint8 unk_128[0x40];            /* +0x128: its hit object */
} Fig8CoreWork;

void fig8_core_update(Fig8CoreWork *w);     /* 8C0CB290 */

#endif

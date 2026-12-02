/* rotor.h: the rotor (match/src/rotor.c): a big piece on list 3 (work 0x154) with its own model turned about its axes,
   a sub-model, and blades (rotor_blade.h) on its arms. It fires rotor shots (rotor_shot.h). Made by rotor_make (its
   update FUN_8c0b42a8, not named yet; draw rotor_draw). Its three recoil counters fall back to 0 on even frames. */
#ifndef ROTOR_H
#define ROTOR_H

#include "sdk.h"
#include "ikmath.h"

typedef struct Rotor {
    Float dist;                     /* +0x00: the distance of the ship (the far one with two) from the centre (njSqrt) */
    Uint8 state;                    /* +0x04: the update's state, 0 to 8 (0 when made) */
    Uint8 level;                    /* +0x05: 14 at the start (the hubs' reach); 0 ends state 4 */
    Uint8 left_a;                   /* +0x06: 7 at the start */
    Uint8 left_b;                   /* +0x07: 7 at the start */
    Float alpha;                    /* +0x08: the material's alpha when under 1 (rotor_draw's own model) */
    Float size;                     /* +0x0C: the blades' scale (rotor_blade_draw) */
    Sint8 port_a;                   /* +0x10: the sound port (snd_midi_play 0x106), -1 none */
    Sint8 port_b;                   /* +0x11: the port of 0x108 */
    Sint8 port_c;                   /* +0x12: the port of 0x109 */
    Sint8 port_d;                   /* +0x13: the port of 0x10A (kept by snd_midi_playing) */
    Uint8 go;                       /* +0x14: 1 starts the blades (their state 0 to 1) */
    Uint8 flag_15;                  /* +0x15: set to 1 when it is hit out (state 4 to 7) */
    Uint8 timer_flag;               /* +0x16: the boss timer's start (boss_timer_create); 1 when state 3 ends */
    Uint8 timer_end;                /* +0x17: the boss timer's end: not 0 sends state 4 to 7, 1 in state 5 */
    Uint16 timer;                   /* +0x18: frames in the state */
    Uint8 pad_1a[2];
    Sint32 spin;                    /* +0x1C: the angle about Y of its own model (0x40002) */
    Sint32 blade_base;              /* +0x20: the blades' base angle (a blade's angle is this plus its offset) */
    Sint32 spin_b;                  /* +0x24: the angle about Y of the sub-model (0x40006, at +0xD0) */
    Sint32 recoil[3];               /* +0x28: three speeds: spin, blade_base, spin_b go up by them each frame; each 1 to 0 by
                                       1 on even frames (rotor_settle); recoil[2] sets the burst speed of a shot (0.01 a unit) */
    Uint8 fade;                     /* +0x34: 1: the rotor's own model is not drawn; the blades finish (state 2) */
    Uint8 sub_count;                /* +0x35: the sub-model is drawn while this is under 16 */
    Uint8 dir_a;                    /* +0x36: 0: recoil[0] goes to -limit_a, else to +limit_a; flipped by state 4 */
    Uint8 dir_b;                    /* +0x37: the same for recoil[1] and limit_b */
    Uint8 dir_c;                    /* +0x38: the same for recoil[2] and limit_c */
    Uint8 pad_39;
    Uint16 limit_a;                 /* +0x3A: the most recoil[0] goes to */
    Uint16 limit_b;                 /* +0x3C */
    Uint16 limit_c;                 /* +0x3E */
    Sint32 unk_40;                  /* +0x40: 0 at the start */
    Float unk_44;                   /* +0x44: 0.25 at the start */
    Sint32 rot[3];                  /* +0x48: the angles about X, Y, Z of its model */
    NJS_POINT3 pos;                 /* +0x54: its place (x, y, z) */
    Sint32 open;                    /* +0x60: state 2's angle (0x100 a frame): its place comes in by njCos of it */
    Float came[3];                  /* +0x64: its place when state 2 began (x, y, z) */
    Uint8 pad_70[0x0C];
    Sint32 came_rot;                /* +0x7C: its angle about Y when state 2 began */
    Uint8 pad_80[4];
    Float drift_x;                  /* +0x84: the speed of x, to the ships' side (up to 0.025) */
    Float drift_y;                  /* +0x88: the speed of y (up to 0.05) */
    Float drift_z;                  /* +0x8C: the speed of z in the end (down by 0.005 a frame) */
    Float matrix[16];               /* +0x90: its matrix (njGetMatrix in rotor_draw; the blades are drawn in it) */
    Float matrix2[16];              /* +0xD0: the sub-model's matrix (the rotor shots are drawn in it) */
    Sint8 beams;                    /* +0x110: 0xFF the beams are off; 0 on (a lamp and the beams' owner byte); 0x80 ending */
    Uint8 pad_111;
    Uint16 beam_time;               /* +0x112: frames the beams have been on */
    Sint32 hub_ang[4];              /* +0x114: the four hubs' angles (spin plus 0x4000 each) */
    NJS_POINT3 hub_pt[4];           /* +0x124: the four hubs' places, 6.25 out at those angles */
} Rotor;

void rotor_make(void);                              /* 8C0B530C */
void rotor_draw(void *work);                        /* 8C0B4110 */
void rotor_settle(Rotor *w);                        /* 8C0B4258 */
void rotor_update(void *work);                      /* 8C0B42A8 (rotor_update.c) */

#endif

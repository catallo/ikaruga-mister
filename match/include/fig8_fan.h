/* fig8_fan.h: the fans of the figure-eight controller (match/src/fig8_fan.c): a model task each, its hit object, and its
   step run once at its make (its sparks' routine, given by the controller). */
#ifndef FIG8_FAN_H
#define FIG8_FAN_H

#include "sdk.h"
#include "model.h"
#include "collide.h"

typedef struct Fig8Fan {        /* 0xE4 bytes: a fan's work (its task header before it) */
    void *owner;                /* +0x00: the figure-eight controller's work */
    Uint8 state;                /* +0x04: 0 at make */
    Uint8 side;                 /* +0x05: the side it is on (0 or 1) */
    Sint8 port;                 /* +0x06: the sound port its end stops (-1: none) */
    Uint8 pad_07[0x0D];
    Uint8 kind;                 /* +0x14: its kind (fig8_fan_make's last argument) */
    Uint8 unk_15;               /* +0x15: 4, 2 or 0 by the stage setting (8C174E18) at make */
    Uint8 motion;               /* +0x16: its motion number (motion_step, the model draw): 0 at make */
    Uint8 pad_17;
    Float frame;                /* +0x18: its motion's frame (motion_step, 0 at make; the draw's frame) */
    NJS_POINT3 place;           /* +0x1C: its place (x, y, z): the draw's origin less the camera's distance in z; the burst's place */
    Uint8 pad_28[4];
    Sint32 ang_y;               /* +0x2C: its turn about y (the draw) */
    Sint32 spin;                /* +0x30: its turn about z: 0x200 a frame (the update) */
    Float pos[2];               /* +0x34: its place on the playfield (point_to_field of its origin) */
    Float z;                    /* +0x3C: 0 (fig8_fan_before) */
    Uint8 pad_40[0x1C];
    ModelNode *nodes;           /* +0x5C: its model's nodes (model_nodes_open 0x30001); node 5's before is fig8_fan_before */
    Float matrix[16];           /* +0x60: its matrix (njGetMatrix in fig8_fan_before) */
    HitObj hit;                 /* +0xA0: its hit object (obj_init: team 0x35, hp 1, power 1) */
    Sint32 (*step)(void *);     /* +0xE0: the step given at make, run once with the work */
} Fig8Fan;

void fig8_fan_before(void *work);                   /* 8C0C96BC */
void fig8_fan_end(void *work);                      /* 8C0C9700 */
void fig8_fan_make(void *owner, Sint32 (*step)(void *), Uint8 side, Uint8 kind); /* 8C0C9730 */

#endif

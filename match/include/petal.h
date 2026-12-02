/* petal.h: a petal of a hub (match/src/petal.c): a piece that sits on its hub's matrix at a radius that opens from
   nothing (state 0) and then waits for the motion (state 1) and turns (state 2) as the hub turns. Made by a task
   (petal_update, draw petal_draw, work 0x6C, list 1); its box (4 points, HitBox) is placed at its own place. */
#ifndef PETAL_H
#define PETAL_H

#include "sdk.h"
#include "collide.h"
#include "hub.h"

/* a petal's work: 0x6C bytes, with its task header before it */
typedef struct Petal {
    Hub *hub;                       /* +0x00: the hub it is on (its angle at +0x0C, its matrix at +0x10) */
    Uint8 state;                    /* +0x04: 0 opens its radius, 1 waits for the motion, 2 turns */
    Uint8 pad_05[3];
    Sint32 phase;                   /* +0x08: the phase (an angle): state 0 counts it to 0x8000, state 2 adds its speed */
    Sint32 speed;                   /* +0x0C: state 2's speed: up to 0x100, 0x80 or 0x40 by the owner's level; 0x80 from state 1 */
    Float lo;                       /* +0x10: the radius's low end (0 at make) */
    Float from;                     /* +0x14: the radius it opens to (make's first float) */
    Float frame;                    /* +0x18: the model's motion frame (motion_step) */
    Float to;                       /* +0x1C: the radius's amplitude in state 2 (make's second float) */
    Float radius;                   /* +0x20: the radius: the length polar_point places it at */
    Float base;                     /* +0x24: the radius's offset in state 2 (set to from at the end of state 0) */
    NJS_POINT3 pos;                 /* +0x28: its place (polar_point, plus the owner's place) */
    Float pts[8];                   /* +0x34: the box's four points (x, y pairs), as the table gives them */
    HitBox box;                     /* +0x54: its box (box_init; area_rotate turns it by the hub's angle) */
} Petal;

Petal *petal_make(Hub *hub, Float from, Float to);              /* 8C0B5794 */
void petal_update(void *work);                                  /* 8C0B55CC */
void petal_draw(void *work);                                    /* 8C0B5514 */
void petal_move(Petal *w);                                      /* 8C0B5570 */

#endif

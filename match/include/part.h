/* part.h: the parts of the bosses and big enemies (match/src/part.c): three kinds of task (list 3) made by
   part_a_make, part_b_make and part_c_make, each a model with a hit object (HitObj at +0x28, set up by part_make of
   body.c from a 0x3C init struct) that is drawn at its place, put in side 3's hit list, and, when its hit points
   run out, burst by kill_fx with a sound. The task's work is 0x7C bytes (0x78 for C) and the room the caller asks
   for (extra_size), which the work's last pointer points at. The callers fill in the callbacks. */
#ifndef PART_H
#define PART_H

#include "sdk.h"
#include "collide.h"
#include "model.h"

/* the first 0x68 bytes of every part's work */
typedef struct Part {
    Uint8 culled;                   /* +0x00: the model draw's answer: not 0 when it was not drawn (then no hit list entry) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (part_move steps it by vel) */
    NJS_POINT3 vel;                 /* +0x10: its speed */
    Angle rot_x;                    /* +0x1C: turned about X (C's draw) */
    Angle rot_y;                    /* +0x20: about Y */
    Angle rot_z;                    /* +0x24: about Z */
    HitObj hit;                     /* +0x28: its hit object (made by part_make; kind | 0x20) */
} Part;

/* family A (model 0x10002, drawn by nodes): update 8C093E0C, draw 8C093CAC */
typedef struct PartA {
    Part p;
    Uint8 unk_68;                   /* +0x68: 0 */
    Uint8 flags;                    /* +0x69: bit 0: not drawn and its motion stopped; bit 1: not in the hit list */
    Uint8 unk_6a;                   /* +0x6A: 0 */
    Uint8 unk_6b;
    Float frame;                    /* +0x6C: its motion's frame (0), up by 2 a frame */
    ModelNode *nodes;               /* +0x70: model_nodes_open(0x10002); the second node draws with 8C042CDA */
    Sint32 (*step)(void *work);     /* +0x74: the caller's routine, called each frame: not 0 ends the part */
    void *extra;                    /* +0x78: the room after the work (0x7C) */
} PartA;

/* family B (model 0x10003, drawn with its motion): update 8C0940C8, draw 8C093F84 */
typedef struct PartB {
    Part p;
    Uint8 unk_68;                   /* +0x68: 0 */
    Uint8 flags;                    /* +0x69: bit 1: not in the hit list; bit 2: the kill is 0x42 (else 0xC2); bit 3: the kill's sound is 9 (else 8) */
    Uint8 unk_6a;
    Uint8 unk_6b;
    Float frame;                    /* +0x6C: its motion's frame (0), up by 1 a frame */
    void (*dying)(void *work);      /* +0x70: 0, or called when its hit points have run out */
    Sint32 (*step)(void *work);     /* +0x74: the caller's routine, called each frame: not 0 ends the part */
    void *extra;                    /* +0x78: the room after the work (0x7C) */
} PartB;

/* family C (model 0x10004, drawn with its motion, turned about X as well): update 8C094360, draw 8C09421C */
typedef struct PartC {
    Part p;
    Uint8 unk_68;                   /* +0x68: 0 */
    Uint8 motion;                   /* +0x69: the motion's number (motion_step's n) */
    Uint8 motion_flags;             /* +0x6A: motion_step's flags (1) */
    Uint8 flags;                    /* +0x6B: bit 2: the kill is 0x42 (else 0xC2) */
    Float frame;                    /* +0x6C: its motion's frame (0), up by 1 a frame */
    Sint32 (*step)(void *work);     /* +0x70: the caller's routine, called each frame: not 0 ends the part */
    void *extra;                    /* +0x74: the room after the work (0x78) */
} PartC;

void part_a_draw(void *work);
void part_a_update(void *work);
void part_a_end(void *work);
PartA *part_a_make(Sint32 *src, Sint32 extra_size);
void part_b_draw(void *work);
void part_b_update(void *work);
PartB *part_b_make(Sint32 *src, Sint32 extra_size);
void part_c_draw(void *work);
void part_c_update(void *work);
PartC *part_c_make(Sint32 *src, Sint32 extra_size);

#endif

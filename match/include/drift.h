/* drift.h: a drifting part (match/src/drift.c): a part made by drift_make (task 8C0C398C, draw drift_draw
   8C0C3738, list 3, work 0x13C + extra), which drift_launch makes from a point and sends along a curve to its place
   (drift_launch_step, its step at +0x134) with a track (DriftTrack, at +0x138) of the curve's ends and angle. */
#ifndef DRIFT_H
#define DRIFT_H

#include "sdk.h"
#include "task.h"

/* a drift's track: the curve from its start (x0, y0, z0) to its end (x1, y1, z1), by an angle (0 to 0x4000) and a sweep
   (its spin at the start's side); a frame counter n for the wait at the end */
typedef struct DriftTrack {
    Uint16 n;                       /* +0x00: the frames waited at the end (0 at launch) */
    Uint8 pad_02[2];
    Float x0, y0, z0;               /* +0x04: the start (the drift's place at launch) */
    Float x1, y1, z1;               /* +0x10: the end (the launch's point) */
    Sint32 angle;                   /* +0x1C: the curve's angle, 0x100 a frame (0 at launch) */
    Sint32 sweep;                   /* +0x20: the spin at the end (0x20000 or 0xFFFE0000 by the start's side) */
} DriftTrack;

/* a drift: its work (0x13C bytes, its task header before it) and its extra */
typedef struct Drift {
    Uint8 visible;                  /* +0x00: the draw's result (obj_model_draw_motion; 0 when it is not shown) */
    Uint8 pad_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (part_make; the curve's point after launch) */
    Float vx, vy;                   /* +0x10: its step a frame, added to pos x and y */
    Float unk_18;                   /* +0x18: 0 at launch */
    Uint8 pad_1c[4];                /* +0x1C */
    Sint32 turn_y;                  /* +0x20: its turn about Y (the draw's njRotateY) */
    Sint32 spin;                    /* +0x24: its turn about Z (the draw's njRotateZ; sweep times the curve's sine) */
    Uint8 hit[0x40];                /* +0x28: its hit object (part_make; team at +0x2A) */
    Uint8 state;                    /* +0x68: the step's state: 0 the curve, 1 the wait, 2 the end (0 at make) */
    Uint8 made;                     /* +0x69: 1 at make (the drift's state when it is made) */
    Uint8 phase;                    /* +0x6A: the motion's frame, passed to the draw (0 at make) */
    Uint8 unk_6b[5];                /* +0x6B: 0 at make; [0] the motion is done (motion_step), [1], [2] the glows' flags, [3], [4] their stops */
    Float scale;                    /* +0x70: the model's frame (the draw's float) */
    Uint8 flag_74;                  /* +0x74: the hold, set by the step (2 at the curve's top, 0 in state 1) */
    Uint8 unk_75;                   /* +0x75: 0 at make; the update's frame count in a motion */
    Uint8 flag_76;                  /* +0x76: set by the step (2 at the curve's top; state 1 waits for it to clear); the shots left */
    Uint8 unk_77;
    NJS_POINT3 pts[4];              /* +0x78: four points the update turns (njCalcPointEx) from DAT_8c0f7928: the shots' places */
    Uint8 alpha;                    /* +0xA8: the low byte of draw_color_a for the first glow */
    Uint8 alpha_b;                  /* +0xA9: the same for the second */
    Uint8 pad_aa[2];
    Float glow_a, glow_b;           /* +0xAC, +0xB0: each glow's size (a glow is drawn above 0) */
    Float matrix_a[16];             /* +0xB4: the matrix at the first glow (njGetMatrix) */
    Float matrix_b[16];             /* +0xF4: the matrix at the second glow */
    Sint32 (*step)(void *d);        /* +0x134: the step, run from the update (drift_launch_step at launch) */
    DriftTrack *track;              /* +0x138: the curve (the room past the work, 0x13C) */
} Drift;

void drift_update(void *work);                                      /* 8C0C398C */
Drift *drift_make(Uint8 *owner, Sint32 extra);                      /* 8C0C3F8C */
void drift_draw(void *work);                                        /* 8C0C3738 */
Drift *drift_launch(Uint8 *from);                                   /* 8C0C4200 */
Sint32 drift_launch_step(void *d);                                 /* 8C0C405C */

#endif

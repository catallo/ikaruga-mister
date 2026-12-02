/* spoke.h: the spokes, a ring of parts that flies out of a centre and turns round it (match/src/spoke.c). spoke_make
   makes twenty-four parts (family B, part.h) in twelve rows of two, each with its extra (SpokeArm: its two orbits) and
   the controller spoke_ctl_make makes (a task of its own, list 3, work 0x48: the count of its parts left and the pod
   record it spawns from). A part waits on the controller and flies out when the controller has ended. */
#ifndef SPOKE_H
#define SPOKE_H

#include "sdk.h"
#include "part.h"

/* an arm's extra (the 8 bytes past its work, +0x13C): what spoke_arm_spec_make sets from the spec */
typedef struct SpokeArmExtra {
    Uint8 side;                     /* +0x00: the spec's side (+0x39): 0 pushes the arm to -x in state 2, else to +x */
    Uint8 unk_01;
    Sint16 unk_02;                  /* +0x02: 0 */
    Float step;                     /* +0x04: the spec's float (+0x1C): the arm's x speed step in state 2 */
} SpokeArmExtra;

/* an arm (task work 0x13C and the room the caller asks for): a part (part_make, with its hit object) and the state its
   step (spoke_arm_state) keeps, its two flash sprites and their matrices. Made by spoke_arm_make (task spoke_arm_draw). */
typedef struct SpokeArmWork {
    Part p;                         /* +0x00 to +0x67: culled, its place (pos), its speed (vel), rot_y (+0x20), rot_z (+0x24),
                                       its hit object (+0x28; team at +0x2A) */
    Uint8 state;                    /* +0x68: 0 waits for its height to fall, 1 for its speed up, 2 pushed in x, 3 slows and ends */
    Uint8 flags;                    /* +0x69: 1 at its making (nothing here reads it) */
    Uint8 motion;                   /* +0x6A: its model's motion (0) */
    Uint8 unk_6b;
    Uint8 unk_6c[4];                /* +0x6C to +0x6F: 0 */
    Float frame;                    /* +0x70: its model's motion frame (0) */
    Uint8 unk_74;                   /* +0x74: 1 once its height is under -15 (state 0), 0 when it turns to 3 */
    Uint8 unk_75;                   /* +0x75: the update's counter (shots and pieces fire on its low bits) */
    Uint8 left;                     /* +0x76: pieces left to fire (state 4 of the motion) */
    Uint8 unk_77;
    NJS_POINT3 pts[4];              /* +0x78: four points (njCalcPointEx of DAT_8c0f2f3c on, in the arm's matrix) */
    Uint8 sprite_a;                 /* +0xA8: the low byte of draw_color_a for the first flash sprite */
    Uint8 sprite_b;                 /* +0xA9: the same for the second */
    Uint8 unk_aa[2];                /* +0xAA, +0xAB */
    Float size_a;                   /* +0xAC: the first flash sprite's size (drawn when above 0; 0 at its making) */
    Float size_b;                   /* +0xB0: the second's */
    Float mat_a[16];                /* +0xB4: its matrix at the first flash (njGetMatrix) */
    Float mat_b[16];                /* +0xF4: its matrix at the second flash (njGetMatrix) */
    Sint32 (*step)(void *work);     /* +0x134: spoke_arm_state, set by spoke_arm_spec_make */
    SpokeArmExtra *extra;           /* +0x138: the room past the work (0x13C) */
} SpokeArmWork;

/* the controller (task work 0x48): spoke_ctl_update */
typedef struct SpokeCtl {
    Uint8 left;                     /* +0x00: its parts still alive (24 at the start; a part's dying takes one off) */
    Uint8 mode;                     /* +0x01: 0 waits (and aims, with no part left), 1 spawns a pod, 2 turns the record */
    Uint8 count;                    /* +0x02: the pods spawned in the mode's round (mode 1: three) */
    Uint8 unk_03;
    Sint16 timer;                   /* +0x04: frames left: ends below 0 */
    Sint16 sub;                     /* +0x06: frames in the mode */
    Float rec_speed;                /* +0x08: the pod record (pod_spawn's 0x40 bytes): its speed, +-12.5 */
    Float rec_drop;                 /* +0x0C: 42.5 */
    Float rec_c[2];                 /* +0x10, +0x14: 0 */
    Sint32 rec_turn;                /* +0x18: 0x8000 */
    Sint32 rec_e;                   /* +0x1C: 0 */
    Float rec_f;                    /* +0x20: +-0.25 */
    Float rec_g;                    /* +0x24: -0.4 */
    Float rec_h;                    /* +0x28: 0 */
    Float rec_i;                    /* +0x2C: +-0.01 */
    Float rec_j[4];                 /* +0x30 to +0x3C: 0 */
    Uint8 flip;                     /* +0x40: the record's side, turned each mode 2 */
    Uint8 rec_pad[7];               /* +0x41 to +0x47 */
} SpokeCtl;

/* the spoke's extra (PartB +0x78, 0x48 bytes): its two orbits and where it hangs */
typedef struct SpokeArm {
    Sint16 unk_00;
    Sint16 unk_02;
    Sint32 ease;                    /* +0x04: the angle of the ease that brings it in (0x80 a frame to 0x4000) */
    Float grow;                     /* +0x08: the growth of rad_a in its last state (0.005 more a frame) */
    Float drift;                    /* +0x0C: added to y each frame; 0.95 of itself a frame in state 1 */
    Sint32 ang_a;                   /* +0x10: the first orbit's angle (0x80 a frame) */
    Sint32 ang_b;                   /* +0x14: the second orbit's angle (less spin a frame) */
    Sint32 spin;                    /* +0x18: -0x200 or 0x100 */
    Float rad_a;                    /* +0x1C: the first orbit's radius (17.5 at the start) */
    Float rad_b;                    /* +0x20: the second orbit's radius (5.0) */
    Float x0;                       /* +0x24: where it was made (x) */
    Float y;                        /* +0x28: its height (y), up by drift a frame */
    Float z;                        /* +0x2C: its depth: z0 eased to 0 (state 0), then pushed up (state 2) */
    Float lift;                     /* +0x30: 10 at the start, eased to 0 */
    Float z0;                       /* +0x34: where it was made (z) */
    NJS_POINT3 orb_a;               /* +0x38: the first orbit's point (polar_point) */
    SpokeCtl *ctl;                  /* +0x44: its controller, 0 once it has gone */
} SpokeArm;

/* a spoke: a family B part (part.h's PartB) with the state its update keeps (spoke_step) */
typedef struct SpokePart {
    Part p;                         /* +0x00 to +0x68 */
    Uint8 state;                    /* +0x68: 0 eases in, 1 waits for the controller, 2 flies out */
    Uint8 unk_69[3];
    Uint8 unk_6c[4];
    void (*dying)(void *work);      /* +0x70: spoke_part_dying: takes one off the controller's count */
    Sint32 (*step)(void *work);     /* +0x74: spoke_step */
    SpokeArm *extra;                /* +0x78 */
} SpokePart;

void spoke_arm_update(void *work);                    /* 8C0B27DC */
void spoke_arm_draw(void *work);                      /* 8C0B258C */
SpokeArmWork *spoke_arm_make(Sint32 *spec, Uint32 room);   /* 8C0B2DD8 */
Sint32 spoke_arm_state(void *work);                   /* 8C0B2EA8 */
SpokeArmWork *spoke_arm_spec_make(Sint32 *spec);      /* 8C0B3040 */
SpokeCtl *spoke_ctl_make(Uint8 left, Sint16 timer);   /* 8C0B31FC */
void spoke_ctl_update(SpokeCtl *w);                   /* 8C0B30A4 */
void spoke_track(SpokePart *w);                       /* 8C0B32AC */
Sint32 spoke_step(SpokePart *w);                      /* 8C0B336C */
void spoke_part_dying(SpokePart *w);                  /* 8C0B34B8 */
void spoke_make(Sint32 *spec);                        /* 8C0B34D0 */

#endif

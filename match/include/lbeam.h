/* lbeam.h: the long straight beams (match/src/lbeam.c): a beam (task on list 4, work 0x138; its update and make
   routines are 8C0935E4 and 8C0939E4, outside this file) is a narrow textured strip along an angle from a place;
   its length is found by a probe (a task, list 4, work 0x5C) that walks along it a step a frame until it reaches
   an area edge, a hit, or the edge of the field. lbeam_draw draws the strip, its glows and the guide line. */
#ifndef LBEAM_H
#define LBEAM_H

#include "sdk.h"
#include "collide.h"

/* a beam's work: 0x138 bytes after the task header */
typedef struct LBeam {
    Uint8 side;                     /* +0x00: bit 0: the second player's colours (kind 7, else 4); bit 1: a white overlay */
    Uint8 probe;                    /* +0x01: 0 no probe walking; else the probe's frame count; bit 7: it has ended */
    Uint8 phase;                    /* +0x02: 0 growing, 1 held, 2 fading out (the probe is made from phase 1 on) */
    Uint8 grow_age;                 /* +0x03: the age at which the growing ends */
    Uint8 alpha;                    /* +0x04: the colour's alpha */
    Uint8 spin_stop;                /* +0x05: the stop byte of the spins it makes (set to 1 when the growing ends) */
    Uint8 anim;                     /* +0x06: a frame counter that picks the end sprite's size and id */
    Uint8 mode;                     /* +0x07: 0: the end drawn flat at its place; else the glowing end (set to 2 by a probe) */
    Uint8 drawn;                    /* +0x08: how many sprites the last draw made */
    Uint8 fade;                     /* +0x09: 0xFF: no guide line; else its alpha (0 to 0x7F, up and back) */
    Sint8 player;                   /* +0x0A: the player the probe's hit was for */
    Uint8 flags;                    /* +0x0B: bit 0: no wave at the end of the growing */
    Uint16 age;                     /* +0x0C: frames since it was made (back to 0 when the growing ends) */
    Uint8 unk_0e[2];
    Float width;                    /* +0x10: the strip's width (the x scale); 0 or less: not drawn */
    Angle angle2;                   /* +0x14: the angle of the glowing end (rand16, new every 8 frames) */
    Uint8 *owner_state;             /* +0x18: its owner's state byte: 0x80 makes the beam fade out */
    Float length;                   /* +0x1C: the strip's length (the y scale): found by lbeam_reach or the probe */
    Float v_off;                    /* +0x20: the strip's texture offset along it (negated into u) */
    void *owner;                    /* +0x24: its owner's work: the beam ends when the owner's task is dying */
    Float *pos;                     /* +0x28: where it starts (x, y, z) */
    Angle *angle;                   /* +0x2C: its angle */
    Float glow;                     /* +0x30: the glow's scale at its start (0: none) */
    Float scale;                    /* +0x34: a scale on all its sizes */
    NJS_TEXTURE_VTX quad[2][4];     /* +0x38: its two quads: x -scale/scale (first/second), y 0/1, z 0; the second is the white overlay's; u and colour set each draw */
    Float matrix[16];               /* +0xF8: the matrix at its start (njGetMatrix) */
} LBeam;

/* a probe's work: 0x5C bytes after the task header */
typedef struct LProbe {
    Uint8 frame;                    /* +0x00: frames walked */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: where it is now */
    HitObj hit;                     /* +0x10: its hit object (made by obj_init): a hit on it ends the probe */
    LBeam *beam;                    /* +0x50: its beam */
    Float t;                        /* +0x54: how far along the beam it is */
    Float step;                     /* +0x58: how far it goes a frame */
} LProbe;

void lbeam_probe_draw(void *work);
void lbeam_probe_update(void *work);
void lbeam_probe_create(Float step, LBeam *beam, Uint8 team);
Float lbeam_reach(Float len, Uint8 player, Angle ang, Float *pos);
Float lbeam_reach_none(Float len, Angle ang, Float *pos);
void lbeam_draw(void *work);
void lbeam_update(void *work);

#endif

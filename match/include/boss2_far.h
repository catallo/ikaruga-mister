/* boss2_far.h: a piece of the second boss drawn farther off (match/src/boss2_far.c, and the drops and sprays made on it:
   boss2_drop.c, boss2_spray.c). A Part (part.h's first 0x68 bytes) with its state (+0x68), its frame (+0x6C), its area
   (a HitBox at +0x74, probed by area_add), its matrix (+0x8C), its step (+0xCC, called each frame by the update) and the
   pointer to its room after the work (+0xD0, 0xD4 bytes with extra). Made by boss2_far_make (task boss2_far_update,
   draw boss2_far_draw, work 0xD4 + extra, list 1). */
#ifndef BOSS2_FAR_H
#define BOSS2_FAR_H

#include "sdk.h"
#include "part.h"
#include "collide.h"

typedef struct Boss2Far {
    Part p;                         /* +0x00: the common part (culled, place, velocity, angles, hit object) */
    Uint8 state;                    /* +0x68: the piece's own state (its step counts it) */
    Uint8 unk_69;                   /* +0x69 */
    Uint8 unk_6a[2];
    Float frame;                    /* +0x6C: the motion's frame */
    Float unk_70;                   /* +0x70: 0 when made */
    HitBox box;                     /* +0x74: its area (box_init, four points), probed by area_add at its place */
    Float matrix[16];               /* +0x8C: its matrix (njGetMatrix) */
    Sint32 (*step)(void *work);     /* +0xCC: the caller's routine, called each frame: not 0 ends the piece */
    void *extra;                    /* +0xD0: the room after the work (0xD4), made by boss2_far_make */
} Boss2Far;

/* the drops and sprays made from a far piece: their parts (part_a_make, 4 bytes of room) follow the piece */
void boss2_far_draw(void *work);                              /* 8C0AB22C */
void boss2_far_update(void *work);                            /* 8C0AB310 */
Boss2Far *boss2_far_make(Sint32 *spec, Uint32 extra);         /* 8C0AB3E0 */

#endif

/* piece_fx.h: the pieces and hit effects (match/src/piece_fx.c): a piece that follows a parent task's place, and an
   effect that flies on from where a shot hit (shot_hit_update). Both run a track (track.h) for their alpha
   steps; their draws (8C08C228, 8C08C2A0, 8C08C318) are not in this file. */
#ifndef PIECE_FX_H
#define PIECE_FX_H

#include "sdk.h"
#include "track.h"

/* a piece or a hit effect: its work 0x44 bytes, list 4 */
typedef struct PieceFx {
    Track track;                    /* +0x00: the track (steps DAT_8c0e06bc) */
    Float grow_x;                   /* +0x0C: a scale, up by 1.05 a frame */
    Float grow_y;                   /* +0x10 */
    Uint32 flags;                   /* +0x14: sprite flags (kind << 16 | 0x21800002) */
    void *parent;                   /* +0x18: the task work it follows (0: none) */
    NJS_POINT3 *parent_pos;         /* +0x1C: the parent's place: copied to pos each frame */
    NJS_POINT3 pos;                 /* +0x20 */
    NJS_POINT3 vel;                 /* +0x2C: a hit effect's speed (shot_hit_update adds it to pos) */
    Float size;                     /* +0x38: the caller's size (fr5 for shot_hit_create, fr4 for piece_create) */
    Uint8 alpha;                    /* +0x3C: 0xFF; down by 0x40 once the track ends, ends below 0x41 */
    Uint8 unk_3D[3];                /* +0x3D: 0 when a piece is made (its use is not known) */
    Uint32 rnd;                     /* +0x40: rand16 at its creation */
} PieceFx;

void piece_update(void *work);
void piece_create(Float size, Uint8 flags, void *parent, NJS_POINT3 *pos, Float *grow, Uint32 rnd);
void piece_spawn(Uint8 flags, void *parent, NJS_POINT3 *pos, Float speed, Float size);
void shot_hit_update(void *work);
void shot_hit_create(Uint8 kind, NJS_POINT3 *pos, NJS_POINT3 *vel, Float scale, Float size);

#endif

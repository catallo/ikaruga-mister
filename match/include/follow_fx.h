/* follow_fx.h: a sprite that follows a place for as long as a track of sprite ids plays (match/src/follow_fx.c):
   a task on list 4 (work 0x38) */
#ifndef FOLLOW_FX_H
#define FOLLOW_FX_H

#include "sdk.h"
#include "track.h"

typedef struct Follow {
    Uint8 alpha;                    /* +0x00: draw_color_a's alpha (0xFF) */
    Uint8 unk_01;                   /* +0x01: 0 */
    Uint8 unk_02[2];
    Track track;                    /* +0x04: its steps' values are the sprite's id */
    Float scale[2];                 /* +0x10: the sprite's scale (x turned over by chance a frame), 1.0 or the creator's */
    Uint32 flags;                   /* +0x18: the sprite's flags (the creator's second argument) */
    void *owner;                    /* +0x1C: the task's work it follows: 0 for none (it ends when that does) */
    Float *place;                   /* +0x20: where it takes its place from each frame while it has an owner */
    NJS_POINT3 pos;                 /* +0x24: its place */
    Float depth;                    /* +0x30: the sprite's depth: 1.001, or 1.0001 with the creator's flag 0x80 */
    Sint32 angle;                   /* +0x34 */
} Follow;

extern TrackStep follow_tracks[4][4];       /* 8C0E06F8: the four tracks of sprite ids */

void follow_draw(void *work);
void follow_update(void *work);
Follow *follow_create(Uint8 kind, Uint32 flags, void *owner, Float *pos, Float *scale, Sint32 angle);

#endif

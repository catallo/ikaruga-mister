/* flash.h: a flash (match/src/flash.c): an effect's sprite that brightens (its colour bytes go up to 0xFF, then
   come down), holds for a time, then fades to an end; a task on list 4 (flash_create). Its work is 0x4C bytes. */
#ifndef FLASH_H
#define FLASH_H

#include "sdk.h"
#include "track.h"

typedef struct Flash {
    Uint8 state;                    /* +0x00: 0 brightens (by step a frame), 1 holds (time frames), 2 fades (by step) */
    Uint8 colour[4];                /* +0x01: the draw's colour (draw_color_b), bytes 0 to 3: colour[0] brightens (from 0) */
    Uint8 flags;                    /* +0x05: flags_create's: 0x10 drawn at its own place */
    Uint8 unk_06[2];
    NJS_POINT3 pos;                 /* +0x08 */
    Float dz;                       /* +0x14: create's first float (fr4): the draw's nearer distance (sprite_draw_here_nearer) */
    NJS_POINT3 vel;                 /* +0x18: added to pos a frame; multiplied by drag */
    Float drag;                     /* +0x24 */
    Float size_x, size_y;           /* +0x28: the sprite's size, up 0.5% a frame */
    Sint32 angle;                   /* +0x30: up by spin a frame */
    Sint32 spin;                    /* +0x34 */
    Uint8 step;                     /* +0x38: how much the colour changes a frame */
    Uint8 unk_39;
    Uint16 time;                    /* +0x3A: the hold time, in frames */
    Uint16 count;                   /* +0x3C: frames in state 1 */
    Track track;                    /* +0x40: its value is the sprite's number */
} Flash;

void flash_update(void *work);
void flash_draw(void *work);
void flash_create(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel, Sint32 angle, Sint32 spin, Uint8 step,
                  Uint16 time, Float dz, Float drag, Float size);

#endif

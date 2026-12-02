/* sprite2d.h: a sprite drawn at a place on the screen (match/src/sprite2d.c): the end of the sprite code, whose
   other routines are in sprite.c */
#ifndef SPRITE2D_H
#define SPRITE2D_H

#include "sdk.h"
#include "sprite.h"

extern SpriteQuadFn *sprite_quads[16];      /* the routines that make a sprite's corners, by flags & 15 */

SpriteQuadFn sprite_quad_plain_scaled;
Sint32 sprite_draw_pos(Uint32 flags, Uint32 id, SpritePos *pos, Angle ang);

#endif

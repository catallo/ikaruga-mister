/* sprite.h: the banks' sprites: textured quads drawn flat on the screen or in the 3D scene (match/src/sprite.c;
   the end of the sprite code, with the routine that draws at a screen position, is sprite2d.c).
   The flags are model.h's. A sprite's id is bank << 16 | set << 8 | sprite.
   (To whoever has sprite2d.c: this header stays as it is: it defines SpritePos and SpriteQuadFn, the names are
   sprite_quad_*, 8C07C204 sprite_quad_pos_scaled is in sprite.c, and sprite2d.h includes this file.) */
#ifndef SPRITE_H
#define SPRITE_H

#include "sdk.h"
#include "model.h"

typedef struct SpritePos {          /* where a sprite goes on the screen */
    Float x, y, z;                  /* z as the PVR takes it (1 / distance) */
    Float sx, sy;                   /* the scale, when flag bit 1 is set */
} SpritePos;

/* a routine that makes a sprite's four corners for the screen (src: offsets from its position, u, v), turned by
   ang, in the colour col; returns 0. The table at 8C0DDA4C (sprite2d.h) has them by flags & 15:
   bit 0: 0 a position in the playfield's sense (the screen lies on its side), 1 the screen's own;
   bit 1: with the position's scale;
   bits 3-2 (with bit 0): 0 all of it stretched by the screen's aspect about its centre, 1 the size stretched,
   2 the position, 3 nothing */
typedef Sint32 SpriteQuadFn(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col);

extern NJS_SCREEN DAT_8c11eb08;         /* Ninja's _nj_screen_ (no name in names_sdk.tsv yet) */
extern Uint32 draw_color_a;             /* the colour of sprites drawn with flag bit 29 (others set its alpha) */
extern Uint32 draw_color_b;             /* ... with bit 28 alone */

void draw_blend(Uint32 flags);
NJS_TEXTURE_VTX *sprite_tex(Uint32 flags, Uint32 id);
Sint32 sprite_draw_3d(Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang);
void sprite_draw_here(Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang);
void sprite_draw_here_nearer(Float dz, Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang);
void sprite_draw_here_z(Float z, Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang);
SpriteQuadFn sprite_quad_field, sprite_quad_field_scaled, sprite_quad_aspect, sprite_quad_size, sprite_quad_pos,
    sprite_quad_plain, sprite_quad_aspect_scaled, sprite_quad_size_scaled, sprite_quad_pos_scaled;

#endif

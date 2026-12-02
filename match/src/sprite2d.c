/* sprite2d.c: a sprite drawn at a place on the screen: the last of the routines that make its corners, their
   table, and the routine that draws */
#include "sdk.h"
#include "sprite.h"
#include "sprite2d.h"

SpriteQuadFn *sprite_quads[16] = {
    sprite_quad_field, sprite_quad_aspect, sprite_quad_field_scaled, sprite_quad_aspect_scaled,
    sprite_quad_field, sprite_quad_size, sprite_quad_field_scaled, sprite_quad_size_scaled,
    sprite_quad_field, sprite_quad_pos, sprite_quad_field_scaled, sprite_quad_pos_scaled,
    sprite_quad_field, sprite_quad_plain, sprite_quad_field_scaled, sprite_quad_plain_scaled,
};

/* 8C07C43C: sprite_quad_plain with the scale: the corners scaled and turned, at the screen position as it is;
   entry 15 of sprite_quads */
Sint32 sprite_quad_plain_scaled(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float sx = p->sx, sy = p->sy;
    Float s, c, qx, qy;
    Uint32 i;

    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            qx = src[i].x * sx;
            qy = src[i].y * sy;
            dst[i].x = c * qx + s * qy + p->x;
            dst[i].y = p->y - (-s * qx + c * qy);
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x * sx + p->x;
            dst[i].y = p->y - src[i].y * sy;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

/* 8C07C5F0: draws a sprite (id: bank << 16 | set << 8 | sprite) at a position, turned by ang: its corners from
   the routine of sprite_quads that flags & 0xE chooses (the even ones: the position is the playfield's).
   Returns 1 if that routine found nothing to draw. */
Sint32 sprite_draw_pos(Uint32 flags, Uint32 id, SpritePos *pos, Angle ang)
{
    NJS_TEXTURE_VTX v[4];
    NJS_TEXTURE_VTX *src;
    Uint32 col;

    src = sprite_tex(flags, id);
    if (flags & DRAW_COLOR) {
        if (flags & DRAW_COLOR_A) col = draw_color_a;
        else col = draw_color_b;
    } else {
        col = 0xFFFFFFFF;
    }
    if (sprite_quads[flags & 0xE](pos, -ang, src, v, col)) return 1;
    draw_blend(flags);
    njDrawTexture2DExStart(1);
    njDrawTexture2DExSetData(v, 4);
    njDrawTexture2DExEnd();
    return 0;
}

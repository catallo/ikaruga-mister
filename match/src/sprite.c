/* sprite.c: the banks' sprites: the blending, a sprite's texture and corners, drawing one in the scene or at
   the current matrix's place on the screen, and the routines that put its four corners on the screen */
#include "sdk.h"
#include "ikmath.h"
#include "model.h"
#include "sprite.h"
#include "sprite2d.h"

#define scr DAT_8c11eb08

Uint32 draw_color_a = 0xFFFFFFFF;
Uint32 draw_color_b = 0xFFFFFFFF;

/* 8C07AFB0: the texture filter, the fog and the blending for what is drawn next, from the flags */
void draw_blend(Uint32 flags)
{
    if (flags & 0x04000000) njTextureFilterMode(NJD_TEXTUREFILTER_POINT_SAMPLE);
    else njTextureFilterMode(NJD_TEXTUREFILTER_BILINEAR);
    draw_fog(flags);
    switch ((flags >> 24) & 3) {
    case 0:
        njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
        njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_INVSRCALPHA);
        break;
    case 1:
        njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
        njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_ONE);
        break;
    case 2:
        njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_INVDESTCOLOR);
        njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_ZERO);
        break;
    }
}

/* 8C07B044: sets the sprite's texture (flag bit 23: a later one of its set, bits 21-16); returns its corners */
NJS_TEXTURE_VTX *sprite_tex(Uint32 flags, Uint32 id)
{
    Uint32 bank, set, n;

    bank = id >> 16;
    id &= 0xFFFF;
    set = id >> 8;
    id &= ~0xFF00;
    njSetTexture(&banks[bank].texlist);
    if (flags & 0x00800000) n = (flags >> 16) & 0x3F; else n = 0;
    njSetTextureNum(banks[bank].sprites[set].texnum + n);
    return &banks[bank].sprites[set].data->quads[id * 4];
}

/* 8C07B0E4: draws a sprite in the scene, at the current matrix (flag bit 8: facing the camera) */
Sint32 sprite_draw_3d(Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang)
{
    NJS_TEXTURE_VTX *q;
    Uint32 col;

    q = sprite_tex(flags, id);
    njPushMatrixEx();
    if (flags & 0x100) {
        njUnitRotPortion(0);
        ang += 0x4000;
    }
    if (ang != 0) njRotateZ(0, ang);
    if (scale != 0) njScale(0, scale->x, scale->y, 1.0f);
    draw_blend(flags);
    if (flags & DRAW_COLOR) {
        if (flags & DRAW_COLOR_A) col = draw_color_a; else col = draw_color_b;
        q[0].col = q[1].col = q[2].col = q[3].col = col;
    }
    njDrawTexture3DEx(q, 4, 1);
    njPopMatrixEx();
    if (flags & DRAW_COLOR) q[0].col = q[1].col = q[2].col = q[3].col = 0xFFFFFFFF;
    return 0;
}

/* 8C07B1C8: draws a sprite on the screen where the current matrix's place is */
void sprite_draw_here(Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang)
{
    NJS_POINT3 p;
    SpritePos s;

    translation_rot(&p);
    njCalcScreen(&p, &s.x, &s.y);
    s.z = 1.0f / -p.z;
    if (scale != 0) {
        s.sx = scale->x;
        s.sy = scale->y;
        flags |= 2;
    }
    sprite_draw_pos(flags | 4, id, &s, ang);
}

/* 8C07B244: the same, its depth taken dz further along z (nearer the camera for a positive dz) */
void sprite_draw_here_nearer(Float dz, Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang)
{
    NJS_POINT3 p;
    SpritePos s;

    translation_rot(&p);
    njCalcScreen(&p, &s.x, &s.y);
    s.z = 1.0f / -(p.z + dz);
    if (scale != 0) {
        s.sx = scale->x;
        s.sy = scale->y;
        flags |= 2;
    }
    sprite_draw_pos(flags | 4, id, &s, ang);
}

/* 8C07B2C8: the same, with the depth given */
void sprite_draw_here_z(Float z, Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang)
{
    NJS_POINT3 p;
    SpritePos s;

    translation_rot(&p);
    njCalcScreen(&p, &s.x, &s.y);
    s.z = z;
    if (scale != 0) {
        s.sx = scale->x;
        s.sy = scale->y;
        flags |= 2;
    }
    sprite_draw_pos(flags | 4, id, &s, ang);
}

/* 8C07B340: the corners for a position in the playfield's sense (the screen lies on its side): the position and
   the sprite turned a quarter */
Sint32 sprite_quad_field(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float x, y, s, c;
    Uint32 i;

    y = p->x - scr.cx + scr.cy;
    x = scr.cx - (p->y - scr.cy);
    s = njSin(ang + 0x4000);
    c = njCos(ang + 0x4000);
    for (i = 0; i < 4; i++) {
        dst[i].x = src[i].x * c + src[i].y * s + x;
        dst[i].y = y - (c * src[i].y + src[i].x * -s);
        dst[i].z = p->z;
        dst[i].u = src[i].u;
        dst[i].v = src[i].v;
        dst[i].col = col;
    }
    return 0;
}

/* 8C07B454: the same with the scale */
Sint32 sprite_quad_field_scaled(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float x, y, sx, sy, s, c, qx, qy;
    Uint32 i;

    sx = p->sx;
    sy = p->sy;
    x = scr.cx - (p->y - scr.cy);
    y = p->x - scr.cx + scr.cy;
    s = njSin(ang + 0x4000);
    c = njCos(ang + 0x4000);
    for (i = 0; i < 4; i++) {
        qx = src[i].x * sx;
        qy = src[i].y * sy;
        dst[i].x = c * qx + s * qy + x;
        dst[i].y = y - (-s * qx + c * qy);
        dst[i].z = p->z;
        dst[i].u = src[i].u;
        dst[i].v = src[i].v;
        dst[i].col = col;
    }
    return 0;
}

/* 8C07B580: the corners for a screen position, the whole of it stretched by the screen's aspect about the
   screen's centre */
Sint32 sprite_quad_aspect(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float cx, cy, ax, ay, s, c;
    Uint32 i;

    cx = scr.cx;
    cy = scr.cy;
    ax = scr.ax;
    ay = scr.ay;
    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x * c + src[i].y * s + p->x;
            dst[i].y = p->y - (c * src[i].y + src[i].x * -s);
            dst[i].x -= cx;
            dst[i].x *= ax;
            dst[i].x += cx;
            dst[i].y -= cy;
            dst[i].y *= ay;
            dst[i].y += cy;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x + p->x;
            dst[i].y = p->y - src[i].y;
            dst[i].x -= cx;
            dst[i].x *= ax;
            dst[i].x += cx;
            dst[i].y -= cy;
            dst[i].y *= ay;
            dst[i].y += cy;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

/* 8C07B804: the corners for a screen position, the sprite's size stretched by the screen's aspect */
Sint32 sprite_quad_size(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float ax, ay, s, c;
    Uint32 i;

    ax = scr.ax;
    ay = scr.ay;
    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            dst[i].x = (src[i].x * c + src[i].y * s) * ax + p->x;
            dst[i].y = p->y - (c * src[i].y + src[i].x * -s) * ay;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x * ax + p->x;
            dst[i].y = p->y - src[i].y * ay;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

/* 8C07B9C4: the corners for a screen position, the position stretched by the screen's aspect about the centre */
Sint32 sprite_quad_pos(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float cx, cy, ax, ay, s, c;
    Uint32 i;

    cx = scr.cx;
    cy = scr.cy;
    ax = scr.ax;
    ay = scr.ay;
    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            dst[i].x = (p->x - cx) * ax + cx;
            dst[i].x += src[i].x * c + src[i].y * s;
            dst[i].y = (p->y - cy) * ay + cy;
            dst[i].y -= c * src[i].y + src[i].x * -s;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = (p->x - cx) * ax + cx;
            dst[i].x += src[i].x;
            dst[i].y = (p->y - cy) * ay + cy;
            dst[i].y -= src[i].y;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

/* 8C07BBD4: the corners for a screen position as it is */
Sint32 sprite_quad_plain(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float s, c;
    Uint32 i;

    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x * c + src[i].y * s + p->x;
            dst[i].y = p->y - (c * src[i].y + src[i].x * -s);
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x + p->x;
            dst[i].y = p->y - src[i].y;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

/* 8C07BD74: sprite_quad_aspect with the scale */
Sint32 sprite_quad_aspect_scaled(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float cx, cy, ax, ay, sx, sy, s, c, qx, qy;
    Uint32 i;

    cx = scr.cx;
    cy = scr.cy;
    ax = scr.ax;
    ay = scr.ay;
    sx = p->sx;
    sy = p->sy;
    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            qx = src[i].x * sx;
            qy = src[i].y * sy;
            dst[i].x = c * qx + s * qy + p->x;
            dst[i].y = p->y - (-s * qx + c * qy);
            dst[i].x -= cx;
            dst[i].x *= ax;
            dst[i].x += cx;
            dst[i].y -= cy;
            dst[i].y *= ay;
            dst[i].y += cy;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x * sx + p->x;
            dst[i].y = p->y - src[i].y * sy;
            dst[i].x -= cx;
            dst[i].x *= ax;
            dst[i].x += cx;
            dst[i].y -= cy;
            dst[i].y *= ay;
            dst[i].y += cy;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

/* 8C07C034: sprite_quad_size with the scale */
Sint32 sprite_quad_size_scaled(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float ax, ay, sx, sy, s, c, qx, qy;
    Uint32 i;

    ax = scr.ax;
    ay = scr.ay;
    sx = p->sx;
    sy = p->sy;
    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            qx = src[i].x * sx;
            qy = src[i].y * sy;
            dst[i].x = (c * qx + s * qy) * ax + p->x;
            dst[i].y = p->y - (-s * qx + c * qy) * ay;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = src[i].x * sx * ax + p->x;
            dst[i].y = p->y - src[i].y * sy * ay;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

/* 8C07C204: sprite_quad_pos with the scale */
Sint32 sprite_quad_pos_scaled(SpritePos *p, Angle ang, NJS_TEXTURE_VTX *src, NJS_TEXTURE_VTX *dst, Uint32 col)
{
    Float cx, cy, ax, ay, sx, sy, s, c, qx, qy;
    Uint32 i;

    cx = scr.cx;
    cy = scr.cy;
    ax = scr.ax;
    ay = scr.ay;
    sx = p->sx;
    sy = p->sy;
    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        for (i = 0; i < 4; i++) {
            qx = src[i].x * sx;
            qy = src[i].y * sy;
            dst[i].x = (p->x - cx) * ax + cx;
            dst[i].x += c * qx + s * qy;
            dst[i].y = (p->y - cy) * ay + cy;
            dst[i].y -= -s * qx + c * qy;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    } else {
        for (i = 0; i < 4; i++) {
            dst[i].x = (p->x - cx) * ax + cx;
            dst[i].x += src[i].x * sx;
            dst[i].y = (p->y - cy) * ay + cy;
            dst[i].y -= src[i].y * sy;
            dst[i].z = p->z;
            dst[i].u = src[i].u;
            dst[i].v = src[i].v;
            dst[i].col = col;
        }
    }
    return 0;
}

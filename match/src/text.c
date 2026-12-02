/* text.c: text in the 16-dot font */
#include "sdk.h"
#include <stdarg.h>
#include <stdio.h>
#include "model.h"
#include "text.h"

TextStep text_steps[4] = { text_step_side, text_step, text_step_side_scaled, text_step_scaled };

Float text_widths[96] = {
    1.0f, 0.5f, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 0.5f, 1.0f, 0.5f, 1.0f,     /*  !"#$%&'()*+,-./ */
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f,     /* 0123456789:;<=>? */
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,     /* @ABCDEFGHIJKLMNO */
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 0.5f, 0.5f, 1.0f,     /* PQRSTUVWXYZ[\]^_ */
    0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.75f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f, 1.0f,    /* `abcdefghijklmno */
    1.0f, 1.0f, 1.0f, 1.0f, 0.75f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,    /* pqrstuvwxyz{|}~  */
};

Float text_align[3] = { 0.0f, -0.5f, -1.0f };

/* 8C07C6A0: the steps on the screen as it stands, on its side: 16 dots */
void text_step_side(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line)
{
    Float s, c;

    if (ang != 0) {
        s = njSin(ang + 0x4000);
        c = njCos(ang + 0x4000);
        adv->x = c * 16.0f;
        adv->y = s * 16.0f;
        line->x = s * -16.0f;
        line->y = c * 16.0f;
    } else {
        adv->x = 0.0f;
        adv->y = 16.0f;
        line->x = -16.0f;
        line->y = 0.0f;
    }
}

/* 8C07C720: the steps on an upright screen */
void text_step(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line)
{
    Float s, c;

    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        adv->x = c * 16.0f;
        adv->y = s * 16.0f;
        line->x = s * -16.0f;
        line->y = c * 16.0f;
    } else {
        adv->x = 16.0f;
        adv->y = 0.0f;
        line->x = 0.0f;
        line->y = 16.0f;
    }
}

/* 8C07C790: as text_step_side, with the position's scale */
void text_step_side_scaled(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line)
{
    Float s, c;

    if (ang != 0) {
        s = njSin(ang + 0x4000);
        c = njCos(ang + 0x4000);
        adv->x = pos->sx * 16.0f * c;
        adv->y = pos->sx * 16.0f * s;
        line->x = pos->sy * -16.0f * s;
        line->y = pos->sy * 16.0f * c;
    } else {
        adv->x = 0.0f;
        adv->y = pos->sx * 16.0f;
        line->x = pos->sy * -16.0f;
        line->y = 0.0f;
    }
}

/* 8C07C83C: as text_step, with the position's scale */
void text_step_scaled(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line)
{
    Float s, c;

    if (ang != 0) {
        s = njSin(ang);
        c = njCos(ang);
        adv->x = pos->sx * 16.0f * c;
        adv->y = pos->sx * 16.0f * s;
        line->x = pos->sy * -16.0f * s;
        line->y = pos->sy * 16.0f * c;
    } else {
        adv->x = pos->sx * 16.0f;
        adv->y = 0.0f;
        line->x = 0.0f;
        line->y = pos->sy * 16.0f;
    }
}

/* 8C07C8D4: draws a string. flags: the sprites' (blending, filter, colour), and 2: scaled by the position's
   scale; 0x300: 0 from the position on, 1 centred on it, 2 ending at it; 0xC00: the same across the line;
   0x800000: the texture (flags >> 16) & 0x3F of the font's set, not the first. A character is a 1/16 by 1/8
   cell of the texture, from ' ', as wide as text_widths says. */
void text_draw(Uint32 flags, char *str, SpritePos *pos, Angle ang)
{
    NJS_TEXTURE_VTX v[4];
    NJS_POINT2 adv, line;
    Float x, y, w, tu, tv, dx, dy;
    Float *wp;
    Uint32 al, c, col;
    Sint32 i;

    text_steps[flags & 2](pos, ang, &adv, &line);
    al = (flags >> 8) & 0xF;
    w = 0.0f;
    for (i = 0; str[i] != 0; i++) {
        text_w[i] = text_widths[str[i] - 0x20];
        w += text_w[i];
    }
    w *= text_align[al & 3];
    x = w * adv.x + pos->x + text_align[al >> 2] * line.x;
    y = w * adv.y + pos->y + text_align[al >> 2] * line.y;
    draw_blend(flags);
    njSetTexture(&banks[0].texlist);        /* bank 0 has the font */
    njSetTextureNum(flags & 0x800000 ? (flags >> 16) & 0x3F : 0);
    if (flags & DRAW_COLOR) {
        if (flags & DRAW_COLOR_A) col = draw_color_a;
        else col = draw_color_b;
    } else {
        col = 0xFFFFFFFF;
    }
    njDrawTexture2DExStart(1);
    for (wp = text_w; *str != 0; str++, wp++) {
        c = *str - 0x20;
        tu = (Float)(c & 0xF) * 0.0625f;
        tv = (Float)(c >> 4) * 0.125f;
        dx = adv.x * *wp;
        dy = adv.y * *wp;
        if (c != 0) {
            v[0].x = x;
            v[0].y = y;
            v[0].z = pos->z;
            v[0].u = tu;
            v[0].v = tv;
            v[0].col = col;
            v[1].x = x + line.x;
            v[1].y = y + line.y;
            v[1].z = pos->z;
            v[1].u = tu;
            v[1].v = tv + 0.125f;
            v[1].col = col;
            v[2].x = x + dx;
            v[2].y = y + dy;
            v[2].z = pos->z;
            v[2].u = tu + *wp * 0.0625f;
            v[2].v = tv;
            v[2].col = col;
            v[3].x = line.x + v[2].x;
            v[3].y = line.y + v[2].y;
            v[3].z = pos->z;
            v[3].u = v[2].u;
            v[3].v = v[1].v;
            v[3].col = col;
            njDrawTexture2DExSetData(v, 4);
        }
        x += dx;
        y += dy;
    }
    njDrawTexture2DExEnd();
}

/* 8C07CB64: a position as the player sees it (x to the right, y down) to the screen's, which is on its side.
   mode 0: from the top left corner; mode 1: from the centre */
void side_pos(Uint8 mode, NJS_POINT2 *out, Float x, Float y)
{
    switch (mode) {
    case 0:
        out->x = 640.0f - y;
        out->y = x;
        break;
    case 1:
        out->x = 320.0f - y;
        out->y = x + 240.0f;
        break;
    }
}

/* 8C07CBA0: printf on the screen, at a column and a line of 16 dots */
void text_printf(Float x, Float y, const char *fmt, ...)
{
    NJS_POINT3 p;
    va_list ap;

    va_start(ap, fmt);
    vsprintf(text_buf, fmt, ap);
    p.x = 640.0f - y * 16.0f;
    p.y = x * 16.0f;
    p.z = 1.0019f;
    text_draw(0x4000000, text_buf, (SpritePos *)&p, 0);
}

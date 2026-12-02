/* mode_sel_draw.c: the mode select's draw (mode_sel_draw.h): the credit messages, the title, the two groups of sprites, the
   options (two or three) with their lit marks, the cursor and, in some states, the number counted. */
#include "sdk.h"
#include "sprite.h"
#include "sprite2d.h"
#include "sprite_text.h"
#include "attract.h"
#include "mode_sel_draw.h"

extern Uint8 play_mode;                 /* 8C174E4C: the players in play (bits 0 and 1) */

Float mode_sel_pos[18][3] = {
    { -32.0f, -160.0f, 1.0017f }, { -32.0f, -136.0f, 1.0017f },
    { 770.0f, 264.0f, 1.0017f }, { 770.0f, 428.0f, 1.0017f }, { 770.0f, 240.0f, 1.0017f }, { 770.0f, 404.0f, 1.0017f },
    { 770.0f, 260.0f, 1.0017f }, { 770.0f, 352.0f, 1.0017f }, { 770.0f, 444.0f, 1.0017f },
    { 770.0f, 220.0f, 1.0017f }, { 770.0f, 312.0f, 1.0017f }, { 770.0f, 404.0f, 1.0017f },
    { 284.0f, 46.0f, 1.0017f }, { 262.0f, 144.0f, 1.0017f }, { 284.0f, 86.0f, 1.0017f }, { 262.0f, 144.0f, 1.0017f },
    { 256.0f, 24.0f, 1.0017f }, { 256.0f, 64.0f, 1.0017f }
};

char s_2d[] = "%2d";             /* 8C114D88: the seconds counted, as the game has it (a named string) */

/* 8C0D0914: the mode select's draw: the credit message of each player in play; the title (sprites 0x20101 and 0x20102,
   alpha the whole screen's); the two groups of three sprites (0x20200 to 2 and 0x20203 to 5, in draw_color_b's alpha);
   for each option (2, or 3 in the three-option layout): the option's frame (0x20100) and its two sprites (0x20006 to
   9, or 0x20000 to 5), the second pair of the frame's depth in its lit alpha; the cursor (four sprites, 0x2000A to
   D, 16 to the left of the option's place, the last one more right); and, in the states 2, 3, 7 and 8, when no bit of the
   mask 1 << (frames / 120 + 1) is set in the frames (the mask is 0 above 0x168 frames), the seconds counted
   (frames / 60) as two digits, in a colour growing with the seconds */
void mode_sel_draw(ModeSelDrawWork *w)
{
    Float (*opt)[3];
    Float *pos;
    Float at[3];
    char text[4];
    Sint32 i, j, n;
    Uint32 id, frames, mask, shade;

    if ((play_mode & 1) == 0) {
        credit_msg_draw(0);
    }
    if ((play_mode & 2) == 0) {
        credit_msg_draw(1);
    }
    ((Uint8 *)&draw_color_a)[3] = w->fade;
    for (id = 0x20101; id < 0x20103; id++) {
        sprite_draw_pos(0x20000000, id, (SpritePos *)mode_sel_pos[16], 0);
    }
    draw_color_b = (Uint32)w->fade << 24;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            sprite_draw_pos(0x10000000, (i == 0 ? 0x20200 : 0x20203) + j, (SpritePos *)mode_sel_pos[12 + i], 0);
        }
    }
    n = 2;
    if (w->three != 0) {
        n = 3;
    }
    opt = w->three == 0 ? &mode_sel_pos[2] : &mode_sel_pos[6];
    for (i = 0; i < n; i++) {
        pos = opt[i];
        ((Uint8 *)&draw_color_a)[3] = w->fade;
        pos[0] = w->x;
        pos[2] = 1.0016f;
        sprite_draw_pos(0x20000000, 0x20100, (SpritePos *)pos, 0);
        ((Uint8 *)&draw_color_a)[3] = w->lit[i];
        pos[2] = 1.0017f;
        if (w->three == 0) {
            if (i == 0) {
                sprite_draw_pos(0x21000000, 0x20006, (SpritePos *)pos, 0);
                sprite_draw_pos(0x21000000, 0x20007, (SpritePos *)pos, 0);
            } else if (i == 1) {
                sprite_draw_pos(0x21000000, 0x20008, (SpritePos *)pos, 0);
                sprite_draw_pos(0x21000000, 0x20009, (SpritePos *)pos, 0);
            }
        } else if (i == 0) {
            sprite_draw_pos(0x21000000, 0x20000, (SpritePos *)pos, 0);
            sprite_draw_pos(0x21000000, 0x20001, (SpritePos *)pos, 0);
        } else if (i == 1) {
            sprite_draw_pos(0x21000000, 0x20002, (SpritePos *)pos, 0);
            sprite_draw_pos(0x21000000, 0x20003, (SpritePos *)pos, 0);
        } else if (i == 2) {
            sprite_draw_pos(0x21000000, 0x20004, (SpritePos *)pos, 0);
            sprite_draw_pos(0x21000000, 0x20005, (SpritePos *)pos, 0);
        }
    }
    ((Uint8 *)&draw_color_a)[3] = w->arrow;
    if (w->three == 0) {
        pos = mode_sel_pos[2 + w->cursor];
    } else {
        pos = mode_sel_pos[6 + w->cursor];
    }
    at[0] = pos[0] - 16.0f;
    at[1] = pos[1];
    at[2] = pos[2];
    sprite_draw_pos(0x25000000, 0x2000A, (SpritePos *)at, 0);
    sprite_draw_pos(0x25000000, 0x2000B, (SpritePos *)at, 0);
    sprite_draw_pos(0x25000000, 0x2000C, (SpritePos *)at, 0);
    at[0] = at[0] + 1.0f;
    sprite_draw_pos(0x25000000, 0x2000D, (SpritePos *)at, 0);
    frames = w->frames;
    if (frames < 0x169) {
        mask = 1 << (frames / 120 + 1);
    } else {
        mask = 0;
    }
    if ((w->state == 7 || w->state == 8 || (Uint16)(w->state - 2) < 2) && (frames & mask) == 0) {
        shade = (Uint16)((frames / 60 * 255) >> 2);
        if (shade > 255) {
            shade = 255;
        }
        draw_color_b = 0xFFFF0000 | shade << 8 | shade;
        sprintf(text, s_2d, frames / 60);
        sprite_digits_draw(0x14000000, mode_sel_pos[0], text);
    }
}

/* text.h: text in the 16-dot font (match/src/text.c). The screen is on its side, so text runs down it. */
#ifndef TEXT_H
#define TEXT_H

#include "sdk.h"
#include "sprite2d.h"

/* the step from one character to the next (adv) and from a line's top to its bottom (line), for an angle */
typedef void (*TextStep)(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line);

extern TextStep text_steps[4];
extern Float text_widths[96];           /* each character's width, in cells, from ' ' */
extern Float text_align[3];
extern Float text_w[40];                /* the widths of the string being drawn */
extern char text_buf[0x200];            /* text_printf's string */

void text_step_side(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line);
void text_step(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line);
void text_step_side_scaled(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line);
void text_step_scaled(SpritePos *pos, Angle ang, NJS_POINT2 *adv, NJS_POINT2 *line);
void text_draw(Uint32 flags, char *str, SpritePos *pos, Angle ang);
void side_pos(Uint8 mode, NJS_POINT2 *out, Float x, Float y);
void text_printf(Float x, Float y, const char *fmt, ...);

#endif

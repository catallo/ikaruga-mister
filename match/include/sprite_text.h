/* sprite_text.h: text made of a bank's sprites (match/src/sprite_text.c). */
#ifndef SPRITE_TEXT_H
#define SPRITE_TEXT_H

#include "sdk.h"

void sprite_digits_draw(Uint32 flags, Float *pos, char *text);      /* 8C0D087C */
void sprite_text_draw(Uint32 flags, Float *pos, char *text);        /* 8C0D1678 */

#endif

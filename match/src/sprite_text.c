/* sprite_text.c: text drawn with sprites from a bank's sets, not the font: the digits (sprite_digits_draw: the
   digits of a string, from the sprite of each character) and the letters (sprite_text_draw: capitals and digits, the
   letters 16 units apart for an I and 24 for the rest). Both start at the position given, shifted to the screen's
   place (x + 80 + 240, y - 80 + 320) and move along by the spacing a character. */
#include "sdk.h"
#include "sprite.h"
#include "sprite2d.h"
#include "sprite_text.h"

/* 8C0D087C: the digits of text (0x30 to 0x39) drawn at pos, each as sprite 0x117DD + the character, 32 units along for
   each character of the text (the others move too, but draw nothing); flags as sprite_draw_pos takes them */
void sprite_digits_draw(Uint32 flags, Float *pos, char *text)
{
    Float at[3];
    Sint32 c;

    at[0] = pos[0] + 80.0f + 240.0f;
    at[1] = (pos[1] - 80.0f) + 320.0f;
    at[2] = pos[2];
    for (; *text != '\0'; text++) {
        c = *text;
        if (0x2F < c && c < 0x3A) {
            sprite_draw_pos(flags, c + 0x117DD, (SpritePos *)at, 0);
        }
        at[0] = at[0] + 32.0f;
    }
}

/* 8C0D1678: the text drawn with sprites from pos, the same screen place: a capital or [ (0x41 to 0x5B) as sprite
   c + 0x1FFBF, a digit as c + 0x117D0, others nothing; then along 16 for an I and 24 for any other character */
void sprite_text_draw(Uint32 flags, Float *pos, char *text)
{
    Float at[3];
    Sint32 c;

    at[0] = pos[0] + 80.0f + 240.0f;
    at[1] = (pos[1] - 80.0f) + 320.0f;
    at[2] = pos[2];
    for (; (c = *text) != '\0'; text++) {
        if (0x41 <= c && c <= 0x5B) {
            sprite_draw_pos(flags, c + 0x1FFBF, (SpritePos *)at, 0);
        } else if (0x2F < c && c < 0x3A) {
            sprite_draw_pos(flags, c + 0x117D0, (SpritePos *)at, 0);
        }
        if (*text == 'I') {
            at[0] = at[0] + 16.0f;
        } else {
            at[0] = at[0] + 24.0f;
        }
    }
}

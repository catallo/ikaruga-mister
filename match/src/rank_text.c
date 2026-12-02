/* rank_text.c: the ranking's text drawn with sprites (rank_text.h): the capitals, [ and the digits of a string, each as a
   sprite of the bank, from the place given shifted to the screen's (x + 80 + 240, y - 80 + 320), 16 along for an I and
   24 for any other character. The same routine as sprite_text_draw (8C0D1678), built again in the ranking's code. */
#include "sdk.h"
#include "sprite.h"
#include "sprite2d.h"
#include "rank_text.h"

/* 8C0D1F60: the text at pos: a capital or [ (0x41 to 0x5B) as sprite c + 0x1FFBF, a digit as c + 0x117D0, others
   nothing; the advance is 16 after an I and 24 after any other character */
void rank_text_draw(Uint32 flags, Float *pos, char *text)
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

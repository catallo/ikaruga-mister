/* strip_3d.c: the strip of textured quads in the 3D scene (strip_3d.h): drawn with the blend of its flags (bit 1 of +7 picks
   the colour), the sprite 0x10C00, and as many vertices as its count (two for each quad, 32 at most). */
#include "sdk.h"
#include "sprite.h"
#include "strip_3d.h"

/* 8C0CE85C: the strip's draw when its count (+4, signed) is above 1: the blend 1 and the colour from +7 (bit 2 gives 0x840000,
   else 0x870000), the texture of sprite 0x10C00, and the vertices from +0xB0, 2 a count (32 when the count is 16 or more) */
void strip_3d_draw(void *work)
{
    Uint8 *p;
    Sint8 count;
    Uint32 flags;
    Sint32 n;

    p = work;
    count = p[4];
    if (count > 1) {
        flags = 0x870000;
        if ((p[7] & 2) != 0) {
            flags = 0x840000;
        }
        if (count < 0x10) {
            n = count << 1;
        } else {
            n = 0x20;
        }
        draw_blend(flags | 0x1000000);
        sprite_tex(flags | 0x1000000, 0x10C00);
        njDrawTexture3DExStart(1);
        njDrawTexture3DExSetData((NJS_TEXTURE_VTX *)(p + 0xB0), n);
        njDrawTexture3DExEnd();
    }
}

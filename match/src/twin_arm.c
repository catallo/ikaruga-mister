/* twin_arm.c: a draw of two arms about a centre (twin_arm_draw): the centre model (0x50003) turned about X by 0x38E and
   then by the work's two angles (X and Z), and two arm models (0x50001) each at its place in the table at 8C116EC0 (z less
   the camera's distance, turned about X by 0x38E), with a sprite (0x50200) at its place when its word is set and the
   sprite may be drawn (no DAT_8c200e20, or DAT_8c200e24 bit 1), and the arm's sprite 0.6 lower; the centre's second model
   (0x50000) last. Each draw counts DAT_8c200e24 up by one. */
#include "sdk.h"
#include "camera.h"
#include "model.h"
#include "sprite.h"
#include "sprite2d.h"
#include "twin_arm.h"

extern NJS_POINT3 DAT_8c116eb4;                     /* 8C116EB4: the centre's place (data, not named here) */
extern NJS_POINT3 DAT_8c116ec0[];                   /* 8C116EC0: the arms' places, 0xC bytes each */
extern Uint8 DAT_8c116ed8[];                        /* 8C116ED8: the arms' sprite places, 12 bytes apart */
extern Sint32 DAT_8c200e20;                         /* 8C200E20 */
extern Sint32 DAT_8c200e24;                         /* 8C200E24: the draw count */

/* 8C0D51F0: the twin arms' draw: the centre (its place, turned about X by 0x38E, then by the work's X and Z), its
   second model; then each arm as above; and the draw count up by one */
void twin_arm_draw(void *work)
{
    Sint32 *param = work;
    Sint32 i;
    Uint16 *shown;
    SpritePos *pos;

    njPushMatrixEx();
    njTranslate(0, DAT_8c116eb4.x, DAT_8c116eb4.y, DAT_8c116eb4.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x38E);
    model_draw(0, 0x50003);
    njRotateX(0, param[0]);
    njRotateZ(0, param[1]);
    model_draw(0, 0x50002);
    njPopMatrixEx();

    for (i = 0; i < 2; i++) {
        pos = (SpritePos *)(DAT_8c116ed8 + 12 * i);
        njPushMatrixEx();
        njTranslate(0, DAT_8c116ec0[i].x, DAT_8c116ec0[i].y, DAT_8c116ec0[i].z - (Float)DAT_8c1e7e90->dist);
        njRotateX(0, 0x38E);
        model_draw(0, 0x50001);
        shown = (Uint16 *)((Uint8 *)param + 8 + 2 * i);
        if (*shown != 0) {
            if (DAT_8c200e20 == 0 || (DAT_8c200e24 & 2) != 0) {
                *((Uint8 *)&draw_color_a + 3) = 0xFF;
                sprite_draw_pos(0x21000000, 0x50200, pos, 0);
            }
            njTranslate(0, 0.0f, -0.6f, 0.0f);
        }
        model_draw(0, 0x50000);
        njPopMatrixEx();
    }
    DAT_8c200e24 = DAT_8c200e24 + 1;
}

/* boss_wheel_aim.c: the boss wheel's aimed shots (boss_wheel.h). The wheel's update (8C0BA398) calls boss_wheel_aim each
   frame in its fourth and fifth states, beside boss_wheel_steps (boss_wheel.c). */
#include "sdk.h"
#include "boss_wheel.h"
#include "wheel_fire.h"

extern Sint32 __l_mods(Sint32 a, Sint32 b);           /* the compiler's signed remainder (8C078228) */
extern Uint8 DAT_8c174e18;                            /* 8C174E18: the game's setting (the shots' extra row is made when not 0) */

/* the wheel's two counters not named in boss_wheel.h: the shot rotation (+0x10, 0 to 5) and the shots made (+0x14) */
typedef struct WheelAim {
    BossCore *core;                 /* +0x00 */
    Uint8 pad_04[0x0C];
    Uint16 rot;                     /* +0x10 */
    Uint16 timer;                   /* +0x12 */
    Uint16 shots;                   /* +0x14 */
    Uint8 pad_16[0x12];
    Uint16 wait;                    /* +0x28 */
} WheelAim;
#define WHEEL_ROT(w) (((WheelAim *)(w))->rot)
#define WHEEL_SHOTS(w) (((WheelAim *)(w))->shots)
#define PARENT(w) ((ShotParent *)(w))

/* 8C0B97D0: the wheel's aimed shots, each 36 frames (its own counter, +0x28). With the core's angle under 0x9000 (the
   first 0x33 shots): an aimed shot at radius 27.5 (kind 1 after the rotation's third step, speed 0x60), and with the
   setting not 0 a second at radius 50 (kind by the shot's parity, speed -64, to fire at 0x16D plus twice the count); at the
   10th and 0x24th shots a ring of twelve at radii 35 and 20, kinds and sides alternating. At 0x9000 or over (the first
   0x66 shots): the same at speed -0x60 (kind 1 for the first three), the second shot at 0x2800 from the angle, speed 0x40,
   to fire at 0xF0 plus twice what is left of 0x66; the ring at the 0x43rd and 0x57th. */
void boss_wheel_aim(BossWheel *w)
{
    BossCore *core = w->core;

    if (core->angle < 0x9000) {
        if (WHEEL_SHOTS(w) < 0x33 && __l_mods((Sint32)w->wait, 0x24) == 0) {
            wheel_aim_make(27.5f, 2 < WHEEL_ROT(w), PARENT(w), -core->angle, 0x60, 0xFFFF);
            if (DAT_8c174e18 != 0) {
                wheel_aim_make(50.0f, WHEEL_SHOTS(w) & 1, PARENT(w), -0x3800 - w->core->angle, -64,
                               WHEEL_SHOTS(w) * 2 + 0x16D);
            }
            WHEEL_ROT(w) = WHEEL_ROT(w) + 1;
            WHEEL_SHOTS(w) = WHEEL_SHOTS(w) + 1;
            if (WHEEL_ROT(w) == 6) {
                WHEEL_ROT(w) = 0;
            }
            if (WHEEL_SHOTS(w) == 0x10 || WHEEL_SHOTS(w) == 0x24) {
                wheel_aim_make(35.0f, 0, PARENT(w), -w->core->angle, 0x40, 0xFFFF);
                wheel_aim_make(35.0f, 0, PARENT(w), 0xC00 - w->core->angle, 0x40, 0xFFFF);
                wheel_aim_make(35.0f, 0, PARENT(w), -(w->core->angle + 0xC00), 0x40, 0xFFFF);
                wheel_aim_make(35.0f, 1, PARENT(w), -w->core->angle, -64, 0xFFFF);
                wheel_aim_make(35.0f, 1, PARENT(w), 0xC00 - w->core->angle, -64, 0xFFFF);
                wheel_aim_make(35.0f, 1, PARENT(w), -(w->core->angle + 0xC00), -64, 0xFFFF);
                wheel_aim_make(20.0f, 1, PARENT(w), -w->core->angle, 0x80, 0xFFFF);
                wheel_aim_make(20.0f, 1, PARENT(w), 0x1000 - w->core->angle, 0x80, 0xFFFF);
                wheel_aim_make(20.0f, 1, PARENT(w), -(w->core->angle + 0x1000), 0x80, 0xFFFF);
                wheel_aim_make(20.0f, 0, PARENT(w), -w->core->angle, -128, 0xFFFF);
                wheel_aim_make(20.0f, 0, PARENT(w), 0x1000 - w->core->angle, -128, 0xFFFF);
                wheel_aim_make(20.0f, 0, PARENT(w), -(w->core->angle + 0x1000), -128, 0xFFFF);
            }
        }
    } else if (WHEEL_SHOTS(w) < 0x66 && __l_mods((Sint32)w->wait, 0x24) == 0) {
        wheel_aim_make(27.5f, WHEEL_ROT(w) < 3, PARENT(w), -core->angle, -0x60, 0xFFFF);
        if (DAT_8c174e18 != 0) {
            wheel_aim_make(50.0f, WHEEL_SHOTS(w) & 1, PARENT(w), 0x2800 - w->core->angle, 0x40,
                           (0x66 - WHEEL_SHOTS(w)) * 2 + 0xF0);
        }
        WHEEL_ROT(w) = WHEEL_ROT(w) + 1;
        if (WHEEL_ROT(w) == 6) {
            WHEEL_ROT(w) = 0;
        }
        WHEEL_SHOTS(w) = WHEEL_SHOTS(w) + 1;
        if (WHEEL_SHOTS(w) == 0x43 || WHEEL_SHOTS(w) == 0x57) {
            wheel_aim_make(35.0f, 0, PARENT(w), -w->core->angle, 0x40, 0xFFFF);
            wheel_aim_make(35.0f, 0, PARENT(w), 0xC00 - w->core->angle, 0x40, 0xFFFF);
            wheel_aim_make(35.0f, 0, PARENT(w), -(w->core->angle + 0xC00), 0x40, 0xFFFF);
            wheel_aim_make(35.0f, 1, PARENT(w), -w->core->angle, -64, 0xFFFF);
            wheel_aim_make(35.0f, 1, PARENT(w), 0xC00 - w->core->angle, -64, 0xFFFF);
            wheel_aim_make(35.0f, 1, PARENT(w), -(w->core->angle + 0xC00), -64, 0xFFFF);
            wheel_aim_make(20.0f, 1, PARENT(w), -w->core->angle, 0x80, 0xFFFF);
            wheel_aim_make(20.0f, 1, PARENT(w), 0x1000 - w->core->angle, 0x80, 0xFFFF);
            wheel_aim_make(20.0f, 1, PARENT(w), -(w->core->angle + 0x1000), 0x80, 0xFFFF);
            wheel_aim_make(20.0f, 0, PARENT(w), -w->core->angle, -128, 0xFFFF);
            wheel_aim_make(20.0f, 0, PARENT(w), 0x1000 - w->core->angle, -128, 0xFFFF);
            wheel_aim_make(20.0f, 0, PARENT(w), -(w->core->angle + 0x1000), -128, 0xFFFF);
        }
    }
}

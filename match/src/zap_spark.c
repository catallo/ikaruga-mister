/* zap_spark.c: the sparks a zap throws (zap_spark.h). Each follows its zap's place with its offset across. While it is far
   from the ship it adds its area (area_add) once it has been drawn; when it comes within 9.5 of the ship it fires a bullet
   and a shot sound, adds a hit to the ship, and ends. Its draw is the zap's motion at the spark's place. */
#include "sdk.h"
#include "task.h"
#include "sound.h"
#include "area.h"
#include "bullet.h"
#include "model.h"
#include "zap.h"
#include "zap_spark.h"

extern Uint32 rand16(void);                     /* 8C079530 */

#define ZAP_CAMERA (*(Sint32 **)0x8C1E7E90)     /* DAT_8c1e7e90: the stage camera's work (its distance at +8) */
#define ZAP_PLAYER (*(Uint8 **)0x8C200DF8)      /* DAT_8c200df8: the ship the sparks are tested against */

/* 8C0B07F8: a spark's draw: the model of its zap's motion, at its place (its depth less the camera's distance), turned
   a quarter about X; the model's answer is kept as culled (1 when it was not drawn) */
void zap_spark_draw(void *work)
{
    ZapSpark *s = work;

    njPushMatrixEx();
    njTranslate(0, s->pos.x, s->pos.y, s->pos.z - (Float)ZAP_CAMERA[2]);
    njRotateX(0, 0x4000);
    s->culled = (Uint8)model_draw_motion(s->zap->frame, 0x8000000, 0x90009, 0);
    njPopMatrixEx();
}

/* 8C0B0878: a spark's update (list 1, work 0x30). Ends when its zap has ended. Else its place follows the zap's (its x plus
   its offset, its y, its z). If the ship is there (the distance is under 9.5), a bullet fires with a random angle and a
   spin, a shot sound plays, the ship's hit count goes up and the spark ends. Else, if it was drawn (culled 0), its area is added */
void zap_spark_update(void *work)
{
    ZapSpark *s = work;
    Zap *z = s->zap;
    Uint8 *pl;

    if (((Task *)z - 1)->dying != 0) {
        task_end(s);
    } else {
        s->pos.x = z->pos.x + s->off;
        s->pos.y = z->pos.y;
        s->pos.z = z->pos.z;
        pl = ZAP_PLAYER;
        if (pl != 0) {
            Float dx = s->pos.x - *(Float *)(pl + 0x40);
            Float dy = s->pos.y - *(Float *)(pl + 0x44);

            if (dx * dx + dy * dy < 90.25f) {
                NJS_POINT3 vel;
                Uint32 angle;
                Sint32 spin;

                vel.x = 0.0f;
                vel.y = 0.0f;
                vel.z = 0.0f;
                angle = rand16();
                spin = (Sint32)(rand16() & 0x1FF) - 0x100;
                bullet_create(0xC2, &s->pos, &vel, angle, spin, 0.0f, 0.95f, 2.5f);
                snd_shot_play(&s->pos, 0x104);
                pl[0xC] = pl[0xC] + 1;
                task_end(s);
                return;
            }
        }
        if (s->culled == 0) {
            area_add((Float *)&s->pos, (Area *)&s->box);
        }
    }
}

/* 8C0B09AC: makes a spark of zap z (list 1, work 0x30, update 8C0B0878, draw 8C0B07F8) at offset off across: its box is
   the four points at 8C0EEC24, its place is the zap's, and it has no area yet (culled 1) */
void zap_spark_make(Zap *z, Float off)
{
    ZapSpark *s = task_create(zap_spark_update, zap_spark_draw, 0x30, 1);

    if (s != 0) {
        box_init(&s->box, (Float *)0x8C0EEC24, 4);
        s->zap = z;
        s->culled = 1;
        s->off = off;
        s->pos.x = z->pos.x + off;
        s->pos.y = z->pos.y;
        s->pos.z = z->pos.z;
    }
}

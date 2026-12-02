/* boss_hit.c: the hit object that rides on the boss wheel (boss_wheel.h): its task (list 3, work 4 bytes, the wheel),
   which is made by the wheel's state 1 and ends when the wheel ends or its hit flag is off */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "camera.h"
#include "boss_wheel.h"

/* 8C0B935C: the hit object's draw: at the wheel's place (less the camera's distance), put in side 3 */
void boss_hit_draw(void *work)
{
    BossWheel *w = *(BossWheel **)work;

    njPushMatrixEx();
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    hit_list_add(3, &w->hit);
    njPopMatrixEx();
}

/* 8C0B93B8: the hit object's update (task list 3): ends when the wheel's task is dying, and when its hit flag is 0 */
void boss_hit_update(void *work)
{
    BossWheel *w = *(BossWheel **)work;

    if (((Task *)w - 1)->dying != 0) {
        task_end(work);
    }
    if (w->hit_on == 0) {
        task_end(work);
    }
}

/* 8C0B93EC: makes the hit object for a wheel (task boss_hit_update, draw boss_hit_draw, list 3, work 4 bytes) */
void boss_hit_make(BossWheel *w)
{
    BossWheel **p = task_create(boss_hit_update, boss_hit_draw, 4, 3);

    if (p != 0) {
        *p = w;
    }
}

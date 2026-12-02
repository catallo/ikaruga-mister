/* wheel_make.h: the boss wheel's make and end (match/src/wheel_make.c). The wheel is a task on list 1 (work 0x7BC, its
   update FUN_8c0ba398, its draw FUN_8c0b9418; boss_wheel.h names its fields that the make sets). */
#ifndef WHEEL_MAKE_H
#define WHEEL_MAKE_H

#include "sdk.h"
#include "boss_core.h"

void wheel_make(BossCore *core);         /* 8C0BB3EC: makes the wheel on a boss core */
void wheel_end(void *work);              /* 8C0BB3A8: the wheel's end: its five arms' model nodes are closed */

#endif

/* fade_task.c: the fade task (list 5, work 4: the level, Ninja's fade: 0 at its start, up by 0.0025 a frame until it
   is past 1, then it ends at 1) and the fog task (list 5, no work: sets the fog's far range to -10000) */
#include "sdk.h"
#include "task.h"
#include "fog.h"
#include "fade_task.h"

extern Uint8 stage_state_q[];                          /* 8C1E7D24: the stage script's state (fog ranges at +0x10C) */

/* 8C09DBF8: a fade's update: the level up by 0.0025 (it ends at 1, the level set to 1); the fog's fade is set to it */
void fade_task_update(void *work)
{
    Float *level = work;
    Float v;

    v = *level + 0.0025f;
    *level = v;
    if (v != 0.0f && *level > 1.0f) {
        *level = 1.0f;
        task_end(level);
    }
    fog_fade_set(*level);
}

/* 8C09DC38: starts a fade: the fog mode is Ninja's fade, its level 0, and the fade task (work 4, list 5) is made at 0 */
void fade_task_start(void)
{
    Float *level;

    fog_mode = 1;
    fog_fade_set(0.0f);
    level = task_create(fade_task_update, 0, 4, 5);
    if (level != 0) {
        *level = 0.0f;
    }
}

/* 8C09DC70: the fog task's update: the far range set to -10000, then the fog range from its near one and that */
void fog_task_update(void *work)
{
    Float *far;

    far = (Float *)(stage_state_q + 0x110);
    *far = -10000.0f;
    fog_range(*(Float *)(stage_state_q + 0x10C), *far);
}

/* 8C09DCA0: makes the fog task (update fog_task_update, no draw, no work, list 5) */
void fog_task_start(void)
{
    task_create(fog_task_update, 0, 0, 5);
}

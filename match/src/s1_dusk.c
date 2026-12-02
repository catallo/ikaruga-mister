/* s1_dusk.c: stage 1's dusk. At stage position 7000 the script calls dusk_begin: a banner task (FUN_8c09e6c0's,
   with its own start and a 600-frame life) and the dusk task, which from position 7500 scrolls the sky faster and
   then slower, waits for the stage's flag +0x35 to clear, turns the fog from black to orange (dusk_start) and then
   rolls the camera to and fro. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "script.h"
#include "fog_lerp.h"
#include "s1_dusk.h"

extern void FUN_8c09e944(void);                             /* 8C09E944: a light set faded in over 90 frames */
extern void FUN_8c09e7d4(void *work);                       /* 8C09E7D4: the dusk task's draw */
extern void FUN_8c09e6c0(void (*init)(void *), void (*update)(void *));     /* 8C09E6C0: a banner task */

/* 8C09E9D8: the fog is put at black with its range at -350 and fades over 300 frames to orange, 220 away */
void dusk_fog(void)
{
    Float to[6];

    FOG_STATE.rgb[0] = 0;
    FOG_STATE.rgb[1] = 0;
    FOG_STATE.rgb[2] = 0;
    FOG_STATE.range_near = -350.0f;
    FOG_STATE.range_far = -350.0f;
    to[0] = 255.0f;
    to[1] = 160.0f;
    to[2] = 100.0f;
    to[3] = -220.0f;
    to[4] = -350.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 300);
}

/* 8C09EA74: the light set (FUN_8c09e944) and the fog of the dusk */
void dusk_start(void)
{
    FUN_8c09e944();
    dusk_fog();
}

/* 8C09EA90: the dusk task's update, by its state; the sky's scroll goes on in all of them but a wait for 7500 */
void dusk_update(void *work)
{
    DuskTask *w = work;

    switch (U8(w->state)) {
    case 0:
        if (stage_state_q.pos < 7500.0f) {
            return;
        }
        w->state++;
        /* fall through */
    case 1:
        if (4.0f > w->scroll_speed) {
            w->scroll_speed = w->scroll_speed + 0.1f;
        } else {
            w->state++;
        }
        break;
    case 2:
        if (w->scroll_speed > 2.0f) {
            w->scroll_speed = w->scroll_speed - 0.005f;
        } else {
            w->state++;
        }
        break;
    case 3:
        if (U8(stage_state_q.flags[15]) == 0) {
            dusk_start();
            w->state++;
        }
        break;
    case 4:
        if (w->roll_speed < 0x38 && (g_frame_run & 1) == 0) {
            w->roll_speed = w->roll_speed + 1;
        }
        w->roll_ang = w->roll_ang + w->roll_speed;
        stage_state_q.cam_ang_add[3] = (Sint32)(-njSin(w->roll_ang) * 4096.0f);
        break;
    }
    w->scroll = w->scroll + w->scroll_speed;
    if (w->scroll > 200.0f) {
        w->scroll = w->scroll - 200.0f;
    }
}

/* 8C09EBC4: makes the dusk task (list 0, work 0x14), all of it zero */
void dusk_create(void)
{
    DuskTask *w;

    w = task_create(dusk_update, FUN_8c09e7d4, 0x14, 0);
    if (w != 0) {
        w->state = 0;
        w->scroll = 0.0f;
        w->scroll_speed = 0.0f;
        w->roll_ang = 0;
        w->roll_speed = 0;
    }
}

/* 8C09EC00: the banner's start (called with its work): two numbers of it, 0x800 and 0xC700 */
void dusk_banner_init(void *work)
{
    ((Sint32 *)work)[5] = 0x800;
    ((Sint32 *)work)[6] = 0xC700;
}

/* 8C09EC10: the banner's update: a count of frames at +2; ends after 600 */
void dusk_banner_update(void *work)
{
    BannerTask *w = work;

    w->count++;
    if (w->count > 600) {
        task_end(work);
    }
}

/* 8C09EC38: makes the banner task */
void dusk_banner_create(void)
{
    FUN_8c09e6c0(dusk_banner_init, dusk_banner_update);
}

/* 8C09EC50: the script's call at 7000: the banner and the dusk task */
void dusk_begin(void)
{
    dusk_banner_create();
    dusk_create();
}

/* scene_env.c: a scene's light and fog at its start (scene_env_init), and its background task (scene_env.h): a model
   under the camera, its motion and its scrolling strips (scene_env_make, scene_env_draw, scene_env_update, scene_env_end). */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "motion.h"
#include "light.h"
#include "fog.h"
#include "fog_lerp.h"
#include "scene_env.h"

extern Uint8 *DAT_8c1e3cec;             /* 8C1E3CEC: a pointer; its +0x1C is a pointer whose +0x2C is the scene's model */
extern Uint8 DAT_8c114c88[];            /* 8C114C88: the camera (njSetCamera) */

/* 8C0D0718: the scene's light (angles 0xF380 and 0xC000, colours 1, no intensity, ambient 0.3, multi colour 0, multi
   ambient 0.3), the fog's colour (60, 70, 50) and fade (0.6) from the stage's fog state, fog_mode 1, and the fog on */
void scene_env_init(void)
{
    light.ax = 0xF380;
    light.ay = 0xC000;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 0.0f;
    light.ambient = 0.3f;
    light.mr = 0.0f;
    light.mg = 0.0f;
    light.mb = 0.0f;
    light.ar = 0.3f;
    light.ag = 0.3f;
    light.ab = 0.3f;
    FOG_STATE.rgb[0] = 60;
    FOG_STATE.rgb[1] = 70;
    FOG_STATE.rgb[2] = 50;
    FOG_STATE.fade = 0.6f;
    fog_mode = 1;
    fog_color(FOG_STATE.rgb[0], FOG_STATE.rgb[1], FOG_STATE.rgb[2]);
    fog_fade_set(FOG_STATE.fade);
    fog_on = 1;
}

/* 8C0D081C: the scene's init, then its task (scene_env_update, scene_env_draw, work 0xC, list 0) with the model's
   strips (cnk_strips_open of the model at the bank entry) and the end 8C0D0810 */
void scene_env_make(void)
{
    SceneEnv *w;

    scene_env_init();
    w = task_create(scene_env_update, scene_env_draw, 0xC, 0);
    if (w != 0) {
        w->strips = cnk_strips_open(*(NJS_CNK_OBJECT **)(*(Uint8 **)(DAT_8c1e3cec + 0x1C) + 0x2C));
        ((Task *)w - 1)->end = scene_env_end;
        w->unk_00 = 0;
        w->frame = 0.0f;
    }
}

/* 8C0D065C: the scene's model drawn under the camera, its two parts (object 0x20000 and 0x20001) at its frame */
void scene_env_draw(void *work)
{
    SceneEnv *w = work;

    njPushMatrixEx();
    njUnitMatrix(0);
    njSetCamera((NJS_CAMERA *)DAT_8c114c88);
    model_draw_motion(w->frame, 0xC0000002, 0x20000, 0);
    model_draw_motion(w->frame, 0xC0000002, 0x20001, 0);
    njPopMatrixEx();
}

/* 8C0D06D8: the strips scroll by (-1, 0) and the motion's frame steps by 0.28 */
void scene_env_update(void *work)
{
    SceneEnv *w = work;

    cnk_strips_scroll(w->strips, -1, 0);
    motion_step(0, 0x20000, 0, &w->frame, 0.28f);
}

/* 8C0D0810: the task's end: the strips closed */
void scene_env_end(void *work)
{
    cnk_strips_close(((SceneEnv *)work)->strips);
}

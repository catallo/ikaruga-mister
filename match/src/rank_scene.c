/* rank_scene.c: the ranking scene's set-up (rank_scene.h): its bank RANKING by name, its light and fog (rank_env_init),
   and its view task (rank_view_make: the model under the camera, rank_view_draw, its motion stepped by rank_view_update). */
#include "sdk.h"
#include "task.h"
#include "light.h"
#include "fog.h"
#include "fog_lerp.h"
#include "model.h"
#include "motion.h"
#include "loader.h"
#include "rank_scene.h"

extern Uint8 DAT_8c174e40;              /* the pause flag (rank_logo.c) */
extern Uint8 PTR_8c1159a0[];            /* 8C1159A0: the RANKING bank's table (LoadEntry lines) */

/* 8C0D3CDC: the bank RANKING (2) loaded by name with its table, the async flag as given */
Sint32 rank_bank_load(Uint8 async)
{
    return bank_load_ex(async, (const char *)0x8C115887, 2, (LoadEntry *)PTR_8c1159a0);   /* "RANKING" */
}

/* 8C0D3F48: the scene's light (the same as rank_light_init's: angles 0xF380 and 0xC000, colours 1, intensity 1, ambient
   0.5, multi colour 1, multi ambient 0.5), its fog: colour 0, the range -200 to -1200, fade 0.6, fog_mode 0 (the fog
   table), the fog on */
void rank_env_init(void)
{
    light.ax = 0xF380;
    light.ay = 0xC000;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.5f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.5f;
    light.ag = 0.5f;
    light.ab = 0.5f;
    FOG_STATE.rgb[0] = 0;
    FOG_STATE.rgb[1] = 0;
    FOG_STATE.rgb[2] = 0;
    FOG_STATE.range_near = -200.0f;
    FOG_STATE.range_far = -1200.0f;
    fog_range(FOG_STATE.range_near, FOG_STATE.range_far);
    FOG_STATE.fade = 0.6f;
    fog_mode = 0;
    fog_color(FOG_STATE.rgb[0], FOG_STATE.rgb[1], FOG_STATE.rgb[2]);
    fog_fade_set(FOG_STATE.fade);
    fog_on = 1;
}

/* 8C0D3ED8: the view's model (object 0x20000 of the bank, in flags 0x40000002) at its motion's frame (work +4), under the
   camera (set up from 8C115980) in the view matrix pushed for it */
void rank_view_draw(void *work)
{
    Float *w = work;

    njPushMatrixEx();
    njUnitMatrix(0);
    njSetCamera((void *)0x8C115980);
    model_draw_motion(w[1], 0x40000002, 0x20000, 0);
    njPopMatrixEx();
}

/* 8C0D3F30: the view's motion steps by a frame (flags 1, object 0x20000, its frame at work +4) */
void rank_view_update(void *work)
{
    Float *w = work;

    motion_step(1, 0x20000, 0, &w[1], 1.0f);
}

/* 8C0D4078: the scene's env (rank_env_init), then the view's task (rank_view_update, rank_view_draw, work 8, list 0)
   with its angle and frame 0 */
void rank_view_make(void)
{
    Float *w;

    rank_env_init();
    w = task_create(rank_view_update, rank_view_draw, 8, 0);
    if (w != 0) {
        w[0] = 0.0f;
        w[1] = 0.0f;
    }
}

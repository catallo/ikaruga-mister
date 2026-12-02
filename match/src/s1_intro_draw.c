/* s1_intro_draw.c: the stage 1 opening's task: its creation (intro_create, 8C09FEDC), its draw (intro_draw, 8C09FD10:
   the flash of lights and the glow at the ships' place, the spins) and its end (intro_end, 8C09FED0: the path is
   freed). The task is intro_update's (s1_intro.c), work IntroTask, list 5. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "script.h"
#include "path.h"
#include "sprite.h"
#include "ikmath.h"
#include "s1_intro.h"
#include "s1_intro_draw.h"

extern PathKey DAT_8c0e72a8[];          /* 8C0E72A8: the opening's path keys */
extern Uint32 draw_color_a;             /* 8C0DD998: the colour of the sprites drawn with bit 29: its low byte is the alpha */
extern Float rand_f(void);              /* 8C07954C */
extern void stage_end_set(Uint32 flags);  /* 8C09D4E8 */
extern void intro_banner_create(void);  /* 8C09ED44 */
extern void path_free(Path *p);         /* 8C079B10 */
extern void cam_set_goal(void *goal);   /* 8C08A0A8: the camera goes to it (frac 1.0) */

/* 8C09FED0: the task's end: its path is freed */
void intro_end(void *work)
{
    IntroTask *w = work;

    path_free(w->path);
}

/* 8C09FD10: the opening's draw: a glow at the place (1.0005 in size) with the flash (once its flash_b is above 0:
   its size with a random swing, drawn three times with the flash's alpha), a random size ring; the glow from
   frame 270 (flash alpha 100) */
void intro_draw(void *work)
{
    IntroTask *w = work;
    NJS_POINT2 sc;
    Float r;

    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, 0.5f);
    if (0.0f < w->flash_b) {
        r = rand_f();
        sc.x = w->flash_a * r * 0.01f + w->flash_b;
        sc.y = sc.x;
        ((Uint8 *)&draw_color_a)[3] = w->flash_alpha;
        sprite_draw_3d(0x21000000, 0x10900, &sc, 0);
        if (4.0f < w->flash_b) {
            sc.x = 4.0f;
            sc.y = 4.0f;
        }
        ((Uint8 *)&draw_color_a)[3] = w->flash_alpha >> 1;
        sprite_draw_here_z(1.0005f, 0x21000000, 0x10A01, &sc, g_frame_run << 4);
        sprite_draw_here_z(1.0005f, 0x21000000, 0x10A01, &sc, -g_frame_run * 16);
        r = rand_f();
        sc.x = r * 0.0125f + 2.5f;
        sc.y = sc.x;
        ((Uint8 *)&draw_color_a)[3] = w->flash_alpha;
        sprite_draw_here_z(1.0005f, 0x21000000, 0x10800, &sc, 0);
        if (w->glow_on != 0) {
            sc.x = w->glow_dir;
            sc.y = sc.x;
            ((Uint8 *)&draw_color_a)[3] = 100;
            sprite_draw_here_z(1.0005f, 0x21870000, 0x10903, &sc, 0);
        }
    }
    njPopMatrixEx();
}

/* 8C09FEDC: makes the opening's task (intro_update, intro_draw, work 0x148, list 5): the camera off, its path opened
   and evaluated at 0 (the speed 4), the camera's goal its angles, the fog and the lights set, the spins' matrix
   taken, the delay 60; then the stage's end is set (1) and the banner is made. Without memory the task is not made,
   but the rest runs */
void intro_create(void)
{
    IntroTask *w;

    DAT_8c1e7e90->on = 0;
    w = task_create(intro_update, intro_draw, 0x148, 5);
    if (w != 0) {
        ((Task *)w - 1)->end = intro_end;
        w->path = path_open(DAT_8c0e72a8);
        w->dist = 0.0f;
        w->speed = 4.0f;
        path_eval(w->path, w->dist, &w->pos, w->ang, &w->extra);
        cam_set_goal(w->ang);
        w->state = 0;
        w->blend = 0.0f;
        w->timer = 0;
        w->flash_state = 0;
        w->flash_alpha = 0;
        w->fog_state = 0;
        w->flash_a = 0.0f;
        w->flash_b = 0.0f;
        w->star_scale = 42.5f;
        w->star_alpha = 120;
        w->glow_on = 0;
        w->ship_state = 0;
        w->ship_ang = 0;
        w->spin_stop = 0;
        w->spin_a = 10.0f;
        w->spin_b = 0.175f;
        w->spin_c = 0.01f;
        njPushMatrixEx();
        njGetMatrix(&w->spin_matrix);
        njPopMatrixEx();
        w->delay = 60;
    }
    stage_end_set(1);
    intro_banner_create();
}

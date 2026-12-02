/* fig8_core.c: the figure-eight's core (fig8_core.h): made when the controller ends (fig8_core_make, which also loads the
   stage's second sound bank), and drawn as its three models and its glow (fig8_core_draw), at the camera's view or at its
   own place and turns. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "collide.h"
#include "object.h"
#include "sprite.h"
#include "sound.h"
#include "fig8_core.h"

extern void FUN_8c0cb290(void *work);           /* 8C0CB290: the core's update (3008 bytes, not named here) */
extern Uint8 stage_state_q[];                   /* 8C1E7D24: the stage's state (byte 0x2D: a flag set here) */
extern Uint8 DAT_8c200e1c;                      /* 8C200E1C: cleared here */
extern Uint8 DAT_8c174e18;                      /* 8C174E18: the stage's setting */
extern HitPart DAT_8c114704[];                  /* 8C114704: the core's hit parts (for both bounds) */
extern Float rand_f(void);                      /* 8C07954C: -1 to 1 */
extern NJS_POINT3 DAT_8c1e7e78;                 /* 8C1E7E78: the camera's view offset (mode 0) */
extern Sint32 DAT_8c1e7e64;                     /* 8C1E7E64 */
extern Sint32 DAT_8c1e7e68;                     /* 8C1E7E68: the view's x angle (mode 0) */
extern Sint32 DAT_8c1e7e6c;                     /* 8C1E7E6C: the view's y angle (mode 0) */
extern Sint32 DAT_8c1e7e70;                     /* 8C1E7E70: the view's second y angle */
extern Sint32 DAT_8c1e7e74;                     /* 8C1E7E74: the view's z angle (taken negative) */

/* 8C0CBFF0: the figure-eight core is made: its task (list 3, work 0x168, update FUN_8c0cb290, draw fig8_core_draw), its
   state 0, its hit object (obj_init: team 0x35, hp 0xFFFF, the parts, kind |= 2) and its hit on; the sound bank
   SFX_ST05B.BIN (async), DAT_8c200e1c 0 and the stage's flag 0x2D set */
void fig8_core_make(void)
{
    Fig8Core *c = task_create(FUN_8c0cb290, fig8_core_draw, 0x168, 3);

    if (c != 0) {
        ((Task *)c - 1)->level = 0x81;
        c->state = 0;
        c->no_models = 0;
        c->frame_a = 0.0f;
        c->frame_b = 0.0f;
        c->frame_c = 0.0f;
        obj_init(&c->hit, 0x35, 0xFFFF, 0xFFFF, DAT_8c114704, DAT_8c114704);
        c->hit.kind = c->hit.kind | 2;
        c->hit_on = 1;
    }
    DAT_8c200e1c = 0;
    sfx_bank_load_q("SFX_ST05B.BIN", 1);
    stage_state_q[0x2D] = 1;
}

/* 8C0CAFCC: the core's draw: its matrix at the camera's view (mode 0: its place, its turns and the view's own), or at its
   place and turns less the camera's distance (mode 1, its hit object listed); its matrix saved unless no_matrix; its
   models 0x40000 always, 0x40001 and 0x40002 unless no_models; its glow sprite, and the second one while its scale is
   above 0 */
void fig8_core_draw(void *work)
{
    Fig8Core *c = work;
    NJS_POINT2 sc;

    njPushMatrixEx();
    if (DAT_8c1e7e90->on == 0) {
        njTranslateEx(&DAT_8c1e7e78);
        njRotateY(0, DAT_8c1e7e6c);
        njRotateX(0, DAT_8c1e7e68);
        njRotateZ(0, -DAT_8c1e7e74);
        njRotateY(0, DAT_8c1e7e70);
        njTranslate(0, c->x, DAT_8c1e7e90->unk_94 - (Float)DAT_8c1e7e90->dist, -c->y);
        njRotateX(0, c->angle_x - 0x4000);
        njRotateY(0, c->angle_y);
        njRotateZ(0, c->angle_z);
    } else if (DAT_8c1e7e90->on == 1) {
        njTranslate(0, c->x, c->y, c->z - (Float)DAT_8c1e7e90->dist);
        njRotateX(0, c->angle_x);
        njRotateY(0, c->angle_y);
        njRotateZ(0, c->angle_z);
        if (c->hit_on != 0) {
            hit_list_add(3, &c->hit);
        }
    }
    if (c->no_matrix == 0) {
        njGetMatrix(&c->matrix);
    }
    model_draw_motion(c->frame_a, 3, 0x40000, 0);
    if (c->no_models == 0) {
        model_draw_motion(c->frame_b, 1, 0x40001, 0);
        model_draw_motion(c->frame_c, 0, 0x40002, 0);
    }
    if (c->glow != 0) {
        Float v = c->glow_size * (rand_f() * 0.125f + 1.0f);

        ((Uint8 *)&draw_color_a)[3] = c->glow_alpha;
        sc.x = v;
        sc.y = v;
        sprite_draw_here_z(1.001f, 0x218E0000, c->glow_id, &sc, 0);
        if (c->glow_scale > 0.0f) {
            sc.x = c->glow_scale;
            sc.y = c->glow_scale;
            sprite_draw_here_z(1.001f, 0x01840000, 0x10900, &sc, 0);
        }
    }
    njPopMatrixEx();
}

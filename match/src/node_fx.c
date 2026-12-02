/* node_fx.c: the flash on a model's node: two crossed sprites round a place (node_flash), and the task that holds a
   model's nodes at a place with that flash (node_fx_create: update node_fx_update, draw node_fx_draw, list 0). */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "game.h"
#include "model.h"
#include "motion.h"
#include "script.h"
#include "node_fx.h"

extern Float rand_f(void);                             /* 8C07954C: -1 to 1 */
extern NJS_VECTOR DAT_8c0e14c0[2];                     /* 8C0E14C0: the two places the flash's sprites go to */

/* 8C095E8C: the flash: for each of the two places, a big sprite and a smaller one a bit in front of it (their
   scales by chance); the big one's colour is set to 0x78 alpha; the sprites' flags take the kind's bit (0x800000
   or 0x840000) and the frame's (the sprite id 0x10A03 or 0x10A02) */
void node_flash(Uint32 kind)
{
    Float big[2], small[2];
    Uint32 flags, id;
    Sint32 i;

    big[0] = (rand_f() * 0.125f + 1.125f) * 0.125f;
    big[1] = big[0];
    small[0] = (rand_f() * 0.125f + 2.0f) * 0.125f;
    small[1] = small[0];
    flags = 0x1000102;
    if ((kind & 1) == 0) {
        flags = flags | 0x840000;
    } else {
        flags = flags | 0x800000;
    }
    if ((g_frame_run & 1) == 0) {
        id = 0x10A03;
    } else {
        id = 0x10A02;
    }
    for (i = 0; i < 2; i++) {
        njPushMatrixEx();
        njTranslateEx(&DAT_8c0e14c0[i]);
        sprite_draw_3d(flags, id, (NJS_POINT2 *)big, 0);
        njTranslate(0, 0.0f, -0.05f, 2.75f);
        ((Uint8 *)&draw_color_a)[3] = 0x78;
        sprite_draw_3d((flags | 0x20000000) & 0xFEFFFFFF, 0x10A02, (NJS_POINT2 *)small, 0);
        njPopMatrixEx();
    }
}

/* 8C095FDC: a node's draw: the model 0x30003 (the bit 0x10000 when the work's byte 1 is set) */
Sint32 node_model_draw(void *work)
{
    Uint32 flags;

    if (((Uint8 *)work)[1] != 0) {
        flags = 0x10000;
    } else {
        flags = 0;
    }
    return model_draw(flags, 0x30003);
}

/* 8C096000: the task's draw: its model (0x30002, motion 2, at its frame) at its place, turned by half a turn, in
   the glow's colour (bit 16 when byte 1 is set); its byte 0 is the model's result, and when it is 0 the flash
   (node_flash) goes on too */
void node_fx_draw(void *work)
{
    NodeFx *w = work;
    Uint32 flags;

    flags = 0x48000000;
    if (w->kind != 0) {
        flags = flags | 0x10000;
    }
    njPushMatrixEx();
    njTranslateEx(&w->pos);
    njRotateY(0, 0x8000);
    ((Uint8 *)w)[0] = model_draw_nodes_motion(w->frame, flags, 0x30002, w->nodes, w, 2);
    if (((Uint8 *)w)[0] == 0) {
        node_flash(w->kind);
    }
    njPopMatrixEx();
}

/* 8C096090: the task's update: when the stage has stopped and its byte 0 is set it ends; else its z goes up 0.1
   and its model's motion goes on (one step) */
void node_fx_update(void *work)
{
    NodeFx *w = work;

    if (stage_state_q.speed == 0.0f && ((Uint8 *)w)[0] != 0) {
        task_end(w);
    } else {
        w->pos.z = w->pos.z + 0.1f;
        motion_step(1, 0x30002, 2, &w->frame, 1.0f);
    }
}

/* 8C0960EC: the task's end: closes the model's nodes */
void node_fx_end(void *work)
{
    model_nodes_close(((NodeFx *)work)->nodes);
}

/* 8C0960F8: makes the flash task (node_fx_update, node_fx_draw, work 0x18, list 0) at the place of src (its x, y, z)
   with the kind byte at src's +0x38; it opens the model's nodes and gives the node its draw (node_model_draw) */
NodeFx *node_fx_create(Float *src)
{
    NodeFx *w;
    ModelNode *nodes;

    w = task_create(node_fx_update, node_fx_draw, 0x18, 0);
    if (w != 0) {
        ((Task *)w - 1)->end = node_fx_end;
        w->pos.x = src[0];
        w->pos.y = src[1];
        w->pos.z = src[2];
        w->done = 0;
        w->kind = ((Uint8 *)src)[0x38];
        w->frame = 0.0f;
        nodes = model_nodes_open(0x30002);
        w->nodes = nodes;
        *(void **)((Uint8 *)nodes + 0x90) = node_model_draw;
    }
    return w;
}

/* boss_side.c: a side of a boss: its work with its model tree and two hit objects (one on each side). Its draw
   shows it while its state is below 2: its place less the camera's distance, turned about X and then 180 degrees
   about Y; when either hit object is in use (and the first is not marked), a point light is on at the place the
   two hit objects' centres give; its model is drawn with its motion and both hit objects go in side 3. A part
   riding on a side (boss_part_draw) is drawn at its place and, while its side's flash byte is set, shows a flash. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "model.h"
#include "obj_draw.h"
#include "object.h"
#include "camera.h"
#include "light.h"
#include "sprite.h"
#include "ikmath.h"
#include "aim.h"
#include "boss_side.h"

extern void FUN_8c0ac834(void *work);           /* 8C0AC834: the side's update (task_create) */
extern void boss_side_end(void *work);           /* 8C0AD5AC: the side's end: DAT_8c200df8 = 0, its model closed */
extern void boss_side_before_none(void *arg);            /* 8C0AD374: a node's before routine (nothing) */
extern void boss_side_turn_before(void *arg);            /* 8C0AD378: a node's before routine (turned about Y by the side's angle) */
extern void LAB_8c042cda(NJS_CNK_MODEL *model); /* 8C042CDA: the node's draw */
extern HitPart DAT_8c0ee750[];                  /* the first hit object's parts of side 0 (8C0EE750) */
extern HitPart DAT_8c0ee798[];
extern HitPart DAT_8c0ee7e0[];                  /* the second hit object's parts (8C0EE7E0) */
extern HitPart DAT_8c0ee828[];
extern Float DAT_8c0ee714[];                    /* the light's colour (8C0EE714) */
extern BossSide *DAT_8c200df8;                  /* 8C200DF8: the side last made (0 when it has ended) */
extern Float rand_f(void);                      /* 8C07954C: -1 to 1 */

/* 8C0AD398: a side's draw (task draw, work 0xFC): while its state is below 2, its place (less the camera's distance)
   is translated to, turned about X by rot_x and 180 degrees about Y. Then the light: when the first hit object is
   not marked (kind & 2 clear) and either hit object is in use (its flag's low nibble), a point light is on at the
   point of the two hit objects' centres (calc_point_rot, then 6 down and 6 out), and the model is drawn with the
   light bit. The model is drawn with its motion, and both hit objects are put in side 3. */
void boss_side_draw(void *work)
{
    BossSide *w = work;
    Uint32 flags = 0x8000001;
    NJS_POINT3 ps;
    NJS_POINT3 pd;

    if (w->state < 2) {
        Uint8 b1, b2;

        njPushMatrixEx();
        njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
        njRotateX(0, w->rot_x);
        njRotateY(0, 0x8000);
        if ((w->hit_a.kind & 2) == 0) {
            b1 = w->hit_a.flag & 0xF;
            b2 = w->hit_b.flag & 0xF;
            if (b1 != 0 || b2 != 0) {
                if (b1 == 0 || b2 == 0) {
                    if (b1 == 0) {
                        ps.x = 10.0f;
                        ps.y = w->hit_b.b2.c[1];
                        ps.z = w->hit_b.b2.c[2];
                    } else {
                        ps.x = -10.0f;
                        ps.y = w->hit_a.b2.c[1];
                        ps.z = w->hit_a.b2.c[2];
                    }
                } else {
                    ps.x = 0.0f;
                    ps.y = (w->hit_a.b2.c[1] + w->hit_b.b2.c[1]) * 0.5f;
                    ps.z = (w->hit_a.b2.c[2] + w->hit_b.b2.c[2]) * 0.5f;
                }
                calc_point_rot(&ps, &pd);
                pd.y = pd.y - 6.0f;
                pd.z = pd.z + 6.0f;
                light_point(1, &pd, DAT_8c0ee714, 12.0f, 24.0f);
                flags = 0x8004001;
            }
        }
        model_draw_nodes_motion(w->frame, flags, 0x30000, w->nodes, w, w->motion);
        hit_list_add(3, &w->hit_a);
        hit_list_add(3, &w->hit_b);
        njPopMatrixEx();
    }
}

/* 8C0AD5C4: makes a side (task_create: update FUN_8c0ac834, draw boss_side_draw, work 0xFC, list 3): its model
   tree (0x30000), its end (boss_side_end), node 3 drawn by LAB_8c042cda and given the before routine boss_side_before_none,
   node 4 given boss_side_turn_before; its place (0, -70, 0); its angles (aim_angle from the place, 0x4000); its two hit
   objects (teams 0x35 and 0x36, hp 400, power 1, marked 0x82); and it is DAT_8c200df8. With no room, DAT_8c200df8 is 0 */
void boss_side_make(void)
{
    BossSide *w = task_create(FUN_8c0ac834, boss_side_draw, 0xFC, 3);

    if (w != 0) {
        ModelNode *nodes = model_nodes_open(0x30000);

        w->nodes = nodes;
        ((Task *)w - 1)->end = boss_side_end;
        nodes[3].draw = LAB_8c042cda;
        nodes[3].before = boss_side_before_none;
        nodes[4].before = boss_side_turn_before;
        w->unk_0C = 0;
        w->unk_28 = 0;
        w->unk_00 = 0;
        w->pos.x = 0.0f;
        w->pos.y = -70.0f;
        w->pos.z = 0.0f;
        w->unk_05[0] = 0;
        w->unk_05[1] = 0;
        w->unk_05[2] = 0;
        w->rot_x = 0x4000;
        w->aim = aim_angle(2, (Float *)&w->pos);
        w->unk_74 = 0x4000;
        w->state = 0;
        w->unk_0A[1] = 0;
        w->unk_0A[0] = 0;
        obj_make(w, &w->hit_a, 0x35, 400, 1, DAT_8c0ee750, DAT_8c0ee798);
        w->hit_a.kind = w->hit_a.kind | 0x82;
        obj_make(w, &w->hit_b, 0x36, 400, 1, DAT_8c0ee7e0, DAT_8c0ee828);
        w->hit_b.kind = w->hit_b.kind | 0x82;
        w->unk_34 = 0;
        w->unk_14 = 0;
        w->unk_20 = 0;
        w->unk_1C = 0;
        w->unk_18 = 0x2000;
        w->flash = 0;
        w->unk_04 = 4;
        w->unk_58 = 1;
        w->unk_59 = 0;
        w->frame = 0.0f;
        w->motion = 0;
    }
    DAT_8c200df8 = w;
}

/* 8C0AD7E4: a part riding on a side (task draw, work 0x80): its model at its place (less the camera's distance) and
   turned about X a quarter and about Y by its angle; the model's result (culled) is kept, and a part that is drawn
   puts its hit object in side 3. Then, while its side's flash byte (parent +0x11) is set: its place, moved by (0, 1,
   2.5), a sprite at depth 1.001 with a random scale (1 +- 0.125), its id by the pattern and its team's bit 0, angle
   0x8000. */
void boss_part_draw(void *work)
{
    BossPart *w = work;
    NJS_POINT2 scale;
    Uint32 flags;
    Uint32 id;

    njPushMatrixEx();
    njTranslate(0, w->p.pos.x, w->p.pos.y, w->p.pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, w->p.rot_y);
    w->p.culled = obj_model_draw(0x8000001, w->model, (DrawObj *)&w->p.hit);
    if (w->p.culled == 0) {
        hit_list_add(3, &w->p.hit);
    }
    njPopMatrixEx();
    if (w->parent->flash != 0) {
        Sint32 team;

        njPushMatrixEx();
        njTranslate(0, w->p.pos.x, w->p.pos.y, w->p.pos.z - (Float)DAT_8c1e7e90->dist);
        njTranslate(0, 0.0f, 1.0f, 2.5f);
        team = (w->p.hit.team & 1) ? 7 : 4;
        scale.x = rand_f() * 0.125f + 1.0f;
        scale.y = scale.x;
        flags = (Uint32)team << 16 | 0x1800000;
        id = ((Uint32)w->pattern >> 1 & 3) + 0x1070C;
        sprite_draw_here_z(1.001f, flags, id, &scale, 0x8000);
        njPopMatrixEx();
    }
}

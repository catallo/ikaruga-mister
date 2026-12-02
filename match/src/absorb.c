/* absorb.c: the puffs of absorbed bullets: a task on list 4 (absorb_puff_create) flies from its place toward the
   ship it is for (absorb_puff_update: pulled toward it, its scale down, its alpha down, ended at 0x10), drawn as a sprite
   at its place, with a second glowing one while its timer is above 0 (absorb_puff_draw). The power for the bullets goes to
   the player too (power_add). */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
extern void power_add(Uint8 pl, Uint8 n);            /* 8C082D78 */
extern void *ships_q[2];                            /* 8C1E7E88: the ships' work by player */
#include "absorb.h"

extern Uint32 rand16(void);                         /* 8C079530 */

/* 8C090BD8: a puff for n bullets absorbed from src (the ship on the side src says): its task (list 4, work 0x3C),
   and the player's power for them */
void absorb_puff_create(AbsorbSrc *src, Uint32 n)
{
    Uint8 side;
    Puff *p;

    side = (src->side_bits & 8) != 0;
    p = task_create(absorb_puff_update, absorb_puff_draw, 0x3C, 4);
    if (p != 0) {
        p->kind = (src->kind_bits & 1) == 0 ? 4 : 7;
        p->pos = src->pos;
        p->vel = src->vel;
        p->side = side;
        p->scale = (Float)(n & 0xFF) * 0.75f + 0.25f;
        p->alpha = 0xFF;
        p->home = 0.0f;
        p->rnd = rand16();
        p->rel.x = p->pos.x - *(Float *)((Uint8 *)ships_q[side] + 0x60);
        p->rel.y = p->pos.y - *(Float *)((Uint8 *)ships_q[side] + 0x64);
        p->rel.z = p->pos.z - *(Float *)((Uint8 *)ships_q[side] + 0x68);
        p->grow = (Float)(n & 0xFF) * 0.125f;
        p->timer = 100.0f;
    }
    power_add(side, n);
}

/* 8C090D34: a puff of one bullet */
void absorb_puff_one(AbsorbSrc *src)
{
    absorb_puff_create(src, 1);
}

/* 8C090AE8: a puff's update: its scale down, its alpha down (ended below 0x10); the timer drains by 10 a frame, its
   grow up by 0.04 while it does; it is pulled toward its ship by home (up to 0.125), and moves on by its speed */
void absorb_puff_update(void *work)
{
    Puff *p = work;
    Float k;
    Float tx;
    Float ty;

    if (p->scale > 0.25f) {
        p->scale = p->scale - 0.25f;
    }
    p->alpha = p->alpha - 0x10;
    if (p->alpha < 0x10) {
        task_end(p);
        return;
    }
    if (p->timer != 0.0f) {
        if (p->timer <= 10.0f) {
            p->timer = 0.0f;
        } else {
            p->timer = p->timer - 10.0f;
            p->grow = p->grow + 0.04f;
        }
    }
    if (p->home < 0.125f) {
        p->home = p->home + 0.0125f;
    }
    k = p->home;
    tx = *(Float *)((Uint8 *)ships_q[p->side] + 0x60);
    ty = *(Float *)((Uint8 *)ships_q[p->side] + 0x64);
    p->vel.x = p->vel.x * (1.0f - k);
    p->vel.y = p->vel.y * (1.0f - k);
    p->vel.x = p->vel.x + (tx - p->pos.x) * k;
    p->vel.y = p->vel.y + (ty - p->pos.y) * k;
    p->pos.x = p->pos.x + p->vel.x;
    p->pos.y = p->pos.y + p->vel.y;
}

/* 8C0909AC: a puff's draw: its sprite at its place (in front of the camera), its alpha in draw_color_a; then, while
   its timer is above 0, a second sprite at its place from the ship (at depth 1), its alpha the timer and its size the
   grow */
void absorb_puff_draw(void *work)
{
    Puff *p = work;
    NJS_POINT2 scale;
    NJS_POINT2 grow;
    Uint8 *ship;

    njPushMatrixEx();
    njTranslate(0, p->pos.x, p->pos.y, p->pos.z - (Float)DAT_8c1e7e90->dist);
    *((Uint8 *)&draw_color_a + 3) = p->alpha;
    scale.x = p->scale;
    scale.y = p->scale;
    sprite_draw_here(((Uint32)p->kind << 16) | 0x25800000, 0x10900, &scale, p->rnd);
    njPopMatrixEx();
    if (p->timer != 0.0f) {
        njPushMatrixEx();
        ship = ships_q[p->side];
        njTranslate(0, p->rel.x + *(Float *)(ship + 0x60), p->rel.y + *(Float *)(ship + 0x64),
                    p->rel.z + *(Float *)(ship + 0x68) - (Float)DAT_8c1e7e90->dist);
        *((Uint8 *)&draw_color_a + 3) = (Uint8)(Sint32)p->timer;
        grow.x = p->grow;
        grow.y = p->grow;
        sprite_draw_here_z(1.0f, ((Uint32)p->kind << 16) | 0x25800000, 0x10901, &grow, 0);
        njPopMatrixEx();
    }
}

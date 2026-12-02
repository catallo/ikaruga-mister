/* piece_fx.c: the pieces and hit effects. A piece (piece_create, piece_spawn) follows a parent task's place
   (piece_update); a hit effect (shot_hit_create) flies on from where a shot hit (shot_hit_update). Both fade out by
   their track and grow by 1.05 a frame. */
#include "sdk.h"
#include "task.h"
#include "track.h"
#include "piece_fx.h"

extern unsigned short rand16(void);                         /* 8C079530 */
extern void FUN_8c08c228(void *work);                        /* 8C08C228: a piece's draw (not named yet) */
extern void FUN_8c08c2a0(void *work);                        /* 8C08C2A0: a hit effect's draw (flags bit 7) */
extern void FUN_8c08c318(void *work);                        /* 8C08C318: a piece's draw (flags bit 6) */
extern TrackStep DAT_8c0e06bc[];                             /* the steps every piece and hit effect runs */

/* 8C08C36C: a piece's update: follows its parent's place (ends when the parent has ended); its track fades it:
   alpha down by 0x40 once the track ends (it ends below 0x41); grows by 1.05 a frame */
void piece_update(void *work)
{
    PieceFx *p = work;

    if (p->parent != 0) {
        if (((Task *)p->parent - 1)->dying != 0) {
            task_end(p);
            return;
        }
        p->pos = *p->parent_pos;
    }
    if (track_step(&p->track) != 0) {
        if (p->alpha < 0x41) {
            task_end(p);
            return;
        }
        p->alpha -= 0x40;
    }
    p->grow_x *= 1.05f;
    p->grow_y *= 1.05f;
}

/* 8C08C404: makes a piece (task piece_update, piece draw by flags: bit 6 8C08C318, bit 7 8C08C2A0, else
   8C08C228; work 0x44, list 4): its place from pos, its parent (0 for none), its grow from grow[0] and grow[1],
   its size, and rnd */
void piece_create(Float size, Uint8 flags, void *parent, NJS_POINT3 *pos, Float *grow, Uint32 rnd)
{
    PieceFx *p;
    void (*draw)(void *);

    if ((flags & 0x40) != 0) {
        draw = FUN_8c08c318;
    } else if ((flags & 0x80) != 0) {
        draw = FUN_8c08c2a0;
    } else {
        draw = FUN_8c08c228;
    }
    p = task_create(piece_update, draw, 0x44, 4);
    if (p != 0) {
        p->unk_3D[0] = 0;
        if (parent == 0) {
            p->parent = 0;
            p->parent_pos = 0;
        } else {
            p->parent = parent;
            p->parent_pos = pos;
        }
        p->pos = *pos;
        p->grow_x = grow[0];
        p->grow_y = grow[1];
        p->flags = ((flags & 0x3F) << 16) | 0x21800002;
        p->size = size;
        p->alpha = 0xFF;
        p->rnd = rnd;
        track_start(&p->track, DAT_8c0e06bc);
    }
}

/* 8C08C4F4: a piece with its grow (speed, speed) and size, at pos for flags, and a random rnd */
void piece_spawn(Uint8 flags, void *parent, NJS_POINT3 *pos, Float speed, Float size)
{
    Float grow[2];

    grow[0] = speed;
    grow[1] = speed;
    piece_create(size, flags, parent, pos, grow, rand16());
}

/* 8C08C544: a hit effect's update: its track as a piece's, then it flies on by its velocity, growing by 1.05 */
void shot_hit_update(void *work)
{
    PieceFx *p = work;

    if (track_step(&p->track) != 0) {
        if (p->alpha < 0x41) {
            task_end(p);
            return;
        }
        p->alpha -= 0x40;
    }
    p->pos.x += p->vel.x;
    p->pos.y += p->vel.y;
    p->pos.z += p->vel.z;
    p->grow_x *= 1.05f;
    p->grow_y *= 1.05f;
}

/* 8C08C5D0: a hit effect at pos flying at vel (task shot_hit_update, list 4; kind bit 7: the draw 8C08C2A0, else
   8C08C228); scale as both grows, size; it has no parent */
void shot_hit_create(Uint8 kind, NJS_POINT3 *pos, NJS_POINT3 *vel, Float scale, Float size)
{
    PieceFx *p;

    p = task_create(shot_hit_update, (kind & 0x80) != 0 ? FUN_8c08c2a0 : FUN_8c08c228, 0x44, 4);
    if (p != 0) {
        p->pos = *pos;
        p->vel = *vel;
        p->parent = 0;
        p->parent_pos = 0;
        p->flags = (kind << 16) | 0x21800002;
        p->grow_x = scale;
        p->grow_y = scale;
        p->size = size;
        p->rnd = rand16();
        p->alpha = 0xFF;
        track_start(&p->track, DAT_8c0e06bc);
    }
}

/* collide.c: the hit records (200, hit_recs) and the lists of hit nodes per side: a record is made for an entity
   that can be hit, follows it, takes its hits and is freed when the entity is gone. Each frame the sides' nodes
   are checked against each other (hit_check); a hit is answered by hit_respond */
#include "sdk.h"
#include "task.h"
#include "area.h"
#include "camera.h"
#include "object.h"
#include "sound.h"
#include "title.h"
#include "collide.h"

/* 8C08ADB0: a record's cost goes up by 10 when the hit object's team is the side given, else by 0x14 */
void hit_bump(Uint32 i, Uint8 team)
{
    HitRec *r;

    i &= 0xFF;
    r = &hit_recs[i];
    if ((r->obj->team & 3) == (team & 3)) {
        r->cost += 10;
        return;
    }
    r->cost += 0x14;
}

/* 8C08ADF0: the same, down */
void hit_drop(Uint32 i, Uint8 team)
{
    HitRec *r;

    i &= 0xFF;
    r = &hit_recs[i];
    if ((r->obj->team & 3) == (team & 3)) {
        r->cost -= 10;
        return;
    }
    r->cost -= 0x14;
}

/* 8C08AE30: the place of a hit record, its (x, y) in the list of places */
Float *hit_pos(Uint8 i)
{
    return hit_recs[i].pos;
}

/* 8C08AF48: a record is live: in use, flagged, and its hit object is hittable (kind 0x80 clear) */
Uint8 hit_live(Uint32 i)
{
    HitRec *r;

    i &= 0xFF;
    r = &hit_recs[i];
    if (r->used == 0) {
        return 0;
    }
    if (r->flag == 0) {
        return 0;
    }
    return (r->obj->kind & 0x80) == 0;
}

/* 8C08AF8C: a record is in use */
Uint8 hit_used(Uint8 i)
{
    return hit_recs[i].used != 0;
}

/* 8C08AE9C: a free record for work (its flag and cost clear), or 0xFF when all 200 are in use */
Uint32 hit_new(void *work)
{
    Uint32 i;
    HitRec *r;

    i = 0;
    while (1) {
        r = &hit_recs[i];
        if (r->used == 0) {
            r->used = 1;
            r->flag = 0;
            r->cost = 0;
            r->work = work;
            return i;
        }
        i++;
        if (i >= 200) {
            break;
        }
    }
    return 0xFF;
}

/* 8C08AE44: the hit records' task (list 3): a record whose entity is dying is freed; otherwise it is kept, its
   flag cleared */
void hit_sweep(void *work)
{
    Uint32 i;
    HitRec *r;

    for (i = 0; i < 200; i++) {
        r = &hit_recs[i];
        if (r->used != 0) {
            if (((Uint8 *)r->work)[-0x17] == 0) {
                r->flag = 0;
            } else {
                r->used = 0;
            }
        }
    }
}

/* 8C08AEF4: the records are cleared (all 200 free), and the sweep (its draw, list 3) made */
void hits_create(void)
{
    Uint32 i;
    void *t;

    t = task_create(0, hit_sweep, 0, 3);
    ((Uint8 *)t)[-0x18] = 200;
    for (i = 0; i < 200; i++) {
        hit_recs[i].used = 0;
    }
}

/* 8C08A6E8: every hit object of every side has its flag (byte 3) cleared */
void hit_clear_flags(void)
{
    Uint32 k;
    HitNode *n;

    for (k = 0; k < 5; k++) {
        for (n = HIT_HEAD(k); n != 0; n = n->next) {
            n->obj->flag = 0;
        }
    }
}

/* 8C08A84C: asks for a place effect at pos (two words): kind 3 always takes the request; kind 2 when none
   of kind 2 or 3 is waiting; kind 1 when none is waiting at all */
void place_fx_request(Sint8 kind, Uint32 *pos)
{
    if (kind == 3) {
        hit_fx_kind = 3;
        hit_fx_pos[0] = pos[0];
        hit_fx_pos[1] = pos[1];
        return;
    }
    if (kind == 2) {
        if (hit_fx_kind < 2) {
            hit_fx_kind = 2;
            hit_fx_pos[0] = pos[0];
            hit_fx_pos[1] = pos[1];
            return;
        }
    } else if (kind == 1 && hit_fx_kind == 0) {
        hit_fx_kind = 1;
        hit_fx_pos[0] = pos[0];
        hit_fx_pos[1] = pos[1];
    }
}

/* 8C08A5E4: a hit object (with hit points) goes in the list of side k if one of its bounds is in view: its node
   is made from the pool, the bounds' places are given to it, and its hit record (if it has one) takes its place
   and object */
void hit_list_add(Sint32 side, HitObj *o)
{
    HitNode *n;
    HitRec *r;

    n = hit_node_next;
    if (o->hp != 0) {
        n->obj = o;
        n->in1 = obj_places(o->kind, &o->b1, &n->b1);
        n->in2 = obj_places(o->kind, &o->b2, &n->b2);
        if (n->in1 != 0 || n->in2 != 0) {
            if (HIT_HEAD(side) == 0) {
                HIT_HEAD(side) = n;
            } else {
                HIT_TAIL(side)->next = n;
            }
            if (o->rec != 0xFF) {
                r = &hit_recs[o->rec];
                r->pos[0] = n->b2.first->x;
                r->pos[1] = n->b2.first->y;
                r->pos[2] = n->b2.first->z;
                r->obj = o;
                r->flag = n->in2;
            }
            n->next = 0;
            HIT_TAIL(side) = n;
            hit_node_next = n + 1;
        }
    }
}

/* 8C08A71C: a hit of object a on object b (at pos, b's place): the damage (a's power, doubled when the teams
   differ) is taken from b's hit points (when b can be hurt); a's flag and b's flag take the team bits; the
   score goes up when a scores; a place effect is asked for */
void hit_respond(Uint8 flags, Sint32 side_a, Sint32 side_b, HitPlace *pos, HitObj *a, HitObj *b)
{
    Uint16 dmg, got;
    Uint8 other;

    dmg = a->power;
    other = (flags & 3) != (b->team & 3);
    if (other) {
        dmg = dmg << 1;
    }
    if (a->only == 0xFF) {
        if (b->rec != 0xFF) {
            hit_last_rec = b->rec;
        }
    } else if (a->only == b->rec) {
        hit_last_rec = b->rec;
    }
    got = 0;
    if ((b->kind & 6) == 0) {
        if (b->hp < dmg) {
            dmg = b->hp;
        }
        b->hp = b->hp - dmg;
        got = dmg;
    }
    b->flag = b->flag | flags;
    if ((b->kind & 4) == 0) {
        if ((b->kind & 2) == 0) {
            a->flag = a->flag | 0x80;
        }
        a->flag = ((b->team & 3) << 4) | a->flag;
        if ((b->kind & 8) == 0 && (a->kind & 1) != 0) {
            score_add((a->team & 8) != 0, got * 10);
        }
        if ((a->kind & 0x40) != 0) {
            if ((b->kind & 2) == 0) {
                if (b->hp > 1) {
                    place_fx_request(other ? 3 : 2, (Uint32 *)pos);
                }
            } else {
                place_fx_request(1, (Uint32 *)pos);
            }
        }
    }
}

/* 8C08A8B0: two hit nodes' places touch: a centre's place when both have one is taken as hitting (1); else the
   first (or the centre) places of the two are tested as spheres */
Uint32 hit_pair(HitNode *a, HitNode *b)
{
    HitPlace *p, *q;

    p = a->b1.centre;
    if (p == 0 || b->b2.centre == 0) {
        if (p == 0) {
            p = a->b1.first;
        }
        q = b->b2.centre;
        if (q == 0) {
            q = b->b2.first;
        }
        return njCollisionCheckSS((NJS_SPHERE *)p, (NJS_SPHERE *)q);
    }
    return 1;
}

/* 8C08A8EC: the collision of side a's nodes with side b's: each pair in range (team, kind, record and the pair
   test) is checked part by part; the first part pair that touches is a hit (hit_respond), and that node pair is
   done */
void hit_check(Sint32 side_a, Sint32 side_b)
{
    HitNode *n1, *n2;
    HitObj *o1, *o2;
    HitPart *p1, *p2;
    HitPlace *pl1, *pl2;
    Uint8 flags;
    Sint8 i1, i2;

    if (HIT_HEAD(side_a) == 0 || HIT_HEAD(side_b) == 0) {
        return;
    }
    for (n1 = HIT_HEAD(side_a); n1 != 0; n1 = n1->next) {
        o1 = n1->obj;
        flags = o1->team & 0xF;
        for (n2 = HIT_HEAD(side_b); n2 != 0; n2 = n2->next) {
            o2 = n2->obj;
            if (o2->hp == 0 || n1->in1 == 0 || n2->in2 == 0) {
                continue;
            }
            if ((flags & (o2->team >> 4)) == 0) {
                continue;
            }
            if ((o1->kind & 0x10) != 0 && (o2->kind & 0x20) == 0) {
                continue;
            }
            if (o1->only != 0xFF && o1->only != o2->rec) {
                continue;
            }
            if (hit_pair(n1, n2) == 0) {
                continue;
            }
            p1 = o1->b1.parts;
            pl1 = n1->b1.first;
            i1 = 0;
            while (1) {
                p2 = o2->b2.parts;
                pl2 = n2->b2.first;
                i2 = 0;
                while (1) {
                    if (njCollisionCheckSS((NJS_SPHERE *)pl1, (NJS_SPHERE *)pl2) != 0) {
                        hit_respond(flags, side_a, side_b, pl2, o1, o2);
                        if ((Sint8)o1->unk_04 < i1) {
                            o1->unk_04 = i1;
                        }
                        if ((Sint8)o2->unk_05 < i2) {
                            o2->unk_05 = i2;
                        }
                        goto next2;
                    }
                    if ((p2->kind & 0x80) != 0) {
                        break;
                    }
                    pl2 = (HitPlace *)((Uint8 *)pl2 + hit_part_step[p2->kind & 0xF] * 4);
                    i2++;
                    p2++;
                }
                if ((p1->kind & 0x80) != 0) {
                    break;
                }
                pl1 = (HitPlace *)((Uint8 *)pl1 + hit_part_step[p1->kind & 0xF] * 4);
                i1++;
                p1++;
            }
next2:
            ;
        }
    }
}

/* 8C08AB18: the collision frame (a task): a waiting place effect's sound is played when its time is up; the
   hit flags are cleared; then the sides are checked (2 with 3, 1 with 4, 4 and 3 with 0) */
void hit_frame(void)
{
    Uint16 snd[4];

    if (hit_fx_wait == 0) {
        if (hit_fx_kind != 0) {
            snd[1] = hit_fx_snd[0];
            snd[2] = hit_fx_snd[1];
            snd[3] = hit_fx_snd[2];
            snd_shot_play((NJS_POINT3 *)hit_fx_pos, snd[hit_fx_kind]);
            hit_fx_wait = 4;
            hit_fx_kind = 0;
        }
    } else {
        hit_fx_wait--;
    }
    hit_clear_flags();
    hit_last_rec = 0xFF;
    hit_check(2, 3);
    hit_check(1, 4);
    hit_check(4, 0);
    hit_check(3, 0);
}

/* 8C08ABBC: the collision's start: the frame task (list 3, 200 frames of its header) and the list's task
   (collide_init as its draw, list 0); then the lists, the areas and the records are cleared */
void hit_start(void)
{
    void *t;

    t = task_create((void (*)(void *))hit_frame, 0, 4, 3);
    ((Uint8 *)t)[-0x18] = 200;
    t = task_create(0, (void (*)(void *))collide_init, 0, 0);
    ((Uint8 *)t)[-0x18] = 200;
    collide_init();
    area_clear();
    hits_create();
    hit_fx_wait = 0;
    hit_fx_kind = 0;
    ((Float *)hit_fx_pos)[2] = 0.0f;
    ((Float *)hit_fx_pos)[1] = 0.0f;
    ((Float *)hit_fx_pos)[0] = 0.0f;
}

/* 8C08AC44: the hit record nearest a point (x, y, z in pt): its place seen through the camera's view (the
   camera's distance taken off z; x halved and y, when above, four times in the mode's view); the nearest record
   whose cost is under its object's hit points, or else the nearest of all; 0xFF when none */
Uint32 hit_nearest(Float *pt, Sint8 mode)
{
    NJS_POINT3 tp;
    Uint32 i, best1, best3;
    HitRec *r;
    Float dx, dy, d, d1, d3;

    njPushMatrixEx();
    njTranslate(0, pt[0], pt[1], pt[2] - (Float)DAT_8c1e7e90->dist);
    njGetTranslation(0, &tp);
    njPopMatrixEx();
    best1 = 0xFF;
    best3 = 0xFF;
    for (i = 0; i < 200; i++) {
        r = &hit_recs[i];
        if (r->used != 0 && r->flag != 0 && (r->obj->kind & 0x80) == 0) {
            dx = tp.x - r->pos[0];
            dy = tp.y - r->pos[1];
            if (mode != 0) {
                if (0.0f < dy) {
                    dy = dy * 4.0f;
                }
                dx = dx * 0.5f;
            }
            d = dy * dy + dx * dx;
            if (best3 == 0xFF || d < d3) {
                d3 = d;
                best3 = i;
            }
            if (r->cost < r->obj->hp) {
                if (best1 == 0xFF || d < d1) {
                    d1 = d;
                    best1 = i;
                }
            }
        }
    }
    if (best1 == 0xFF) {
        best1 = best3;
    }
    return best1;
}

/* 8C08AADC: the lists emptied, the hit node pool and the next free place block reset */
void collide_init(void)
{
    Uint32 k;

    for (k = 0; k < 5; k++) {
        HIT_TAIL(k) = 0;
        HIT_HEAD(k) = 0;
    }
    hit_node_next = hit_node_pool;
    hit_place_next = hit_place_pool;
}

/* 8C08B00C: a box of count points (pts), its bounds fitted */
void box_init(HitBox *b, Float *pts, Uint16 count)
{
    b->count = count;
    b->pts = pts;
    b->flags = 0;
    box_fit(b);
}

/* 8C08AFA8: the box's bounds: the least and the most of its points' x and y */
void box_fit(HitBox *b)
{
    Float *p = b->pts;
    Uint16 i;
    Float x, y;

    b->minx = p[0];
    b->maxx = p[0];
    b->miny = p[1];
    b->maxy = p[1];
    for (i = 1; i < b->count; i++) {
        x = p[2 * i];
        y = p[2 * i + 1];
        if (x < b->minx) {
            b->minx = x;
        }
        if (b->maxx < x) {
            b->maxx = x;
        }
        if (y < b->miny) {
            b->miny = y;
        }
        if (b->maxy < y) {
            b->maxy = y;
        }
    }
}

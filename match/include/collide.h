/* collide.h: the hit records and the hit lists (match/src/collide.c). A hit object (HitObj) is a thing that can
   be hit, with two bounds of parts (object.c makes them); a hit record (HitRec, 200 of them) is one object in
   play; the lists per side hold the hit nodes (HitNode) that are checked against each other each frame. */
#ifndef COLLIDE_H
#define COLLIDE_H

#include "sdk.h"

/* a place: a sphere (x, y, z, radius), as njCollisionCheckSS takes it; 0x10 bytes. The place blocks are made in
   a pool (hit_place_pool) by obj_part_places */
typedef struct HitPlace {
    Float x, y, z, r;
} HitPlace;

/* a part of an object's bounds: kind 0 is a point at the object's origin with the radius data * 0.0001 (data is
   an integer); kind 1 a point (data: its x, y, z, radius); kind 0x80 in the kind's bit 7 ends the list */
typedef struct HitPart {
    Uint32 kind;                    /* +0x00 */
    Uint32 data;                    /* +0x04 */
} HitPart;

/* the bounds of an object's parts (0x18 bytes): the parts' count, their centre and the radius about it */
typedef struct HitBounds {
    Uint32 n;                       /* +0x00 the parts' count */
    Float c[3];                     /* +0x04 the centre: the mean of the kind 1 parts' points */
    Float radius;                   /* +0x10 the most of each part's radius plus its distance from the centre */
    HitPart *parts;                 /* +0x14 the list, ended by a kind with bit 7 */
} HitBounds;

/* the places of a bounds for one hit node (8 bytes): the centre's place (0 when the bounds has one part) and the
   first part's place; the parts' places follow it in hit_place_pool */
typedef struct HitPlaces {
    HitPlace *centre;               /* +0x00 */
    HitPlace *first;                /* +0x04 */
} HitPlaces;

/* a hit object: 0x40 bytes. It is made by obj_make (object.c) in a shot's, enemy's or player's work */
typedef struct HitObj {
    Uint16 kind;                    /* +0x00: 0x80 not hittable (hit_live); 0x100 always in view (obj_places) */
    Uint8 team;                     /* +0x02: bits 0-3 what it hits (AND with the other's team >> 4); bits 0-1 its side */
    Uint8 flag;                     /* +0x03: cleared by hit_clear_flags each frame; hit_respond sets bits here */
    Uint8 unk_04;                   /* +0x04: 0xFF when made; the highest part index it was hit at (hit_check) */
    Uint8 unk_05;                   /* +0x05: 0xFF when made; the highest part index of its second bounds hit */
    Uint16 power;                   /* +0x06: the damage a hit does (hit_respond), doubled when the team differs */
    Uint16 hp;                      /* +0x08: its hit points; a hit takes them down (0: cannot be hit) */
    Uint16 hp_max;                  /* +0x0A: its hit points when made */
    Uint8 rec;                      /* +0x0C: its hit record (hit_new); 0xFF: none */
    Uint8 only;                     /* +0x0D: the one record it can hit (its rec); 0xFF: any */
    HitBounds b1;                   /* +0x10: its first bounds of parts */
    HitBounds b2;                   /* +0x28: its second bounds of parts */
} HitObj;

/* a hit record: 0x20 bytes, 200 at hit_recs */
typedef struct HitRec {
    Uint8 used;                     /* +0x00: 1 when in use (hit_new); 0 when free */
    Uint8 flag;                     /* +0x01: the side of the hit node (its byte +5); cleared by hit_sweep while alive */
    Uint16 cost;                    /* +0x02: up by 10 or 0x14 a hit (hit_bump), down again (hit_drop) */
    Uint8 unk_04[8];
    void *work;                     /* +0x0C: the entity's work (its task's dying byte is at -0x17) */
    Float pos[3];                   /* +0x10: the place (x, y, z) */
    HitObj *obj;                    /* +0x1C: the hit object */
} HitRec;

/* a hit node: 0x1C bytes, made in hit_node_pool (the lists of each side, linked by next) */
typedef struct HitNode {
    HitObj *obj;                    /* +0x00 */
    Uint8 in1;                      /* +0x04: 1 when the object's first bounds is in view (obj_places) */
    Uint8 in2;                      /* +0x05: the same for its second bounds (the record's flag) */
    Uint8 unk_06[2];
    HitPlaces b1;                   /* +0x08 */
    HitPlaces b2;                   /* +0x10 */
    struct HitNode *next;           /* +0x18 */
} HitNode;

/* a box: the bounds of points (x, y pairs at pts, count of them): min and max of each */
typedef struct HitBox {
    Uint16 flags;                   /* +0x00: 0 when made */
    Uint16 count;                   /* +0x02 */
    Float minx, miny, maxx, maxy;   /* +0x04 .. +0x10 */
    Float *pts;                     /* +0x14 */
} HitBox;

/* the hit globals (8C1E7E94 .. 8C1FDED8) */
extern HitRec hit_recs[200];                /* 8C1FDED8: the hit records */
extern Uint32 hit_lists[11];                /* 8C1E7EA4: side k's head at [2k+1], its tail at [2k+2] (HIT_HEAD) */
extern HitNode hit_node_pool[];             /* 8C1E7ED0: the hit nodes */
extern HitNode *hit_node_next;              /* 8C1F5ED0: the next free hit node */
extern HitPlace hit_place_pool[];           /* 8C1F5ED4: the place blocks */
extern HitPlace *hit_place_next;            /* 8C1FDED4: the next free place block */
extern Uint8 hit_fx_wait;                   /* 8C1E7E94: frames until the next place effect sound */
extern Uint8 hit_fx_kind;                   /* 8C1E7E98: the place effect waiting (0: none; 1, 2, 3: its kind) */
extern Uint32 hit_fx_pos[3];                /* 8C1E7E9C: the place of the waiting effect (x, y, z) */
extern Uint8 hit_last_rec;                  /* 8C0E0420: the record hit last (0xFF: none this frame) */
extern Sint32 hit_part_step[16];             /* 8C0E0424: how far a part's place moves on, in words, by its kind */
extern Uint16 hit_fx_snd[3];                /* 8C0E0430: the sound of each place effect kind */

#define HIT_HEAD(k) (*(HitNode **)&hit_lists[2 * (k) + 1])
#define HIT_TAIL(k) (*(HitNode **)&hit_lists[2 * (k) + 2])

void box_init(HitBox *b, Float *pts, Uint16 count);
void box_fit(HitBox *b);
void place_fx_request(Sint8 kind, Uint32 *pos);

Uint32 hit_new(void *work);
void hit_bump(Uint32 i, Uint8 team);
void hit_drop(Uint32 i, Uint8 team);
Uint8 hit_live(Uint32 i);
Uint8 hit_used(Uint8 i);
Float *hit_pos(Uint8 i);
void hit_sweep(void *work);
void hits_create(void);
void collide_init(void);
void hit_clear_flags(void);
void hit_list_add(Sint32 side, HitObj *o);
void hit_respond(Uint8 flags, Sint32 side_a, Sint32 side_b, HitPlace *pos, HitObj *a, HitObj *b);
Uint32 hit_pair(HitNode *a, HitNode *b);
void hit_check(Sint32 side_a, Sint32 side_b);
void hit_frame(void);
void hit_start(void);
Uint32 hit_nearest(Float *pt, Sint8 mode);

#endif

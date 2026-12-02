/* object.c: an object made of parts (ObjPart, object.h), the bounds of an object's parts for the hit test (the
   hit object of collide.h), and the test that a box is in the camera's view */
#include "sdk.h"
#include "model.h"
#include "camera.h"
#include "ikmath.h"
#include "object.h"

/* 8C089D2C: draws n parts at the current matrix: each is turned (Y, X, Z, degrees to angles), scaled, and its
   model drawn with flags 0 */
void obj_draw_parts(ObjPart *parts, Uint32 n)
{
    Uint32 i;

    for (i = 0; i < n; i++) {
        njPushMatrixEx();
        njTranslateEx(&parts[i].pos);
        njRotateY(0, (Sint32)((Float)parts[i].rot[1] * 182.04445f));
        njRotateX(0, (Sint32)((Float)parts[i].rot[0] * 182.04445f));
        njRotateZ(0, (Sint32)((Float)parts[i].rot[2] * 182.04445f));
        njScaleEx(&parts[i].scale);
        model_draw(0, parts[i].model);
        njPopMatrixEx();
    }
}

/* 8C08A234: an object part's bounds: the parts' count, the centre (the mean of the points of the kind 1 parts)
   and the radius (the most of each part's radius plus its distance from the centre) */
void obj_bounds(HitBounds *b)
{
    Uint32 n;
    HitPart *p;
    Float *v;
    Float r, dx, dy, dz, maxr, d;

    b->c[0] = 0.0f;
    b->c[1] = 0.0f;
    b->c[2] = 0.0f;
    n = 1;
    p = b->parts;
    while (1) {
        if ((p->kind & 0xF) == 1) {
            v = (Float *)p->data;
            b->c[0] += v[0];
            b->c[1] += v[1];
            b->c[2] += v[2];
        }
        if ((p->kind & 0x80) != 0) {
            break;
        }
        n++;
        p++;
    }
    b->n = n;
    if (n > 1) {
        d = 1.0f / (Float)n;
        b->c[0] *= d;
        b->c[1] *= d;
        b->c[2] *= d;
    }
    p = b->parts;
    maxr = 0.0f;
    while (1) {
        if ((p->kind & 0xF) == 0) {
            r = (Float)(Sint32)p->data * 0.0001f;
            dx = -b->c[0];
            dy = -b->c[1];
            dz = -b->c[2];
        } else if ((p->kind & 0xF) == 1) {
            v = (Float *)p->data;
            r = v[3];
            dx = v[0] - b->c[0];
            dy = v[1] - b->c[1];
            dz = v[2] - b->c[2];
        }
        r = r + njSqrt(dx * dx + dy * dy + dz * dz);
        if (maxr < r) {
            maxr = r;
        }
        if ((p->kind & 0x80) != 0) {
            break;
        }
        p++;
    }
    b->radius = maxr;
}

/* 8C08A394: an object's set-up: no flags, its team (bits 0-3), hit points (hp, and its maximum), its power, and
   its two bounds of parts (each fitted when given; 0: none). No hit record yet (0xFF) */
void obj_init(HitObj *o, Uint8 team, Uint16 hp, Uint16 power, HitPart *parts1, HitPart *parts2)
{
    o->kind = 0;
    o->flag = 0;
    o->team = team;
    o->unk_04 = 0xFF;
    o->unk_05 = 0xFF;
    o->power = power;
    o->hp_max = hp;
    o->hp = hp;
    o->b1.parts = parts1;
    if (parts1 != 0) {
        obj_bounds(&o->b1);
    }
    o->b2.parts = parts2;
    if (parts2 != 0) {
        obj_bounds(&o->b2);
    }
    o->only = 0xFF;
    o->rec = 0xFF;
}

/* 8C08A3E8: obj_init, and the object takes a hit record in the work (hit_new; its record: 0xFF when all are used) */
void obj_make(void *work, HitObj *o, Uint8 team, Uint16 hp, Uint16 power, HitPart *parts1, HitPart *parts2)
{
    obj_init(o, team, hp, power, parts1, parts2);
    o->rec = hit_new(work);
}

/* 8C08A424: the places of a bounds' parts: out's first place is the next free one; each kind 0 part is at the
   origin turned (translation_rot), each kind 1 part is its point turned (calc_point_rot); the radius of each
   goes into its place's fourth word */
void obj_part_places(HitBounds *b, HitPlaces *out)
{
    HitPart *p;
    HitPlace *pl;

    out->first = hit_place_next;
    p = b->parts;
    while (1) {
        pl = hit_place_next;
        if ((p->kind & 0xF) == 0) {
            translation_rot((NJS_POINT3 *)pl);
            pl->r = (Float)(Sint32)p->data * 0.0001f;
            hit_place_next = pl + 1;
        } else if ((p->kind & 0xF) == 1) {
            calc_point_rot((NJS_POINT3 *)p->data, (NJS_POINT3 *)pl);
            pl->r = ((Float *)p->data)[3];
            hit_place_next = pl + 1;
        }
        if ((p->kind & 0x80) != 0) {
            break;
        }
        p++;
    }
}

/* 8C08A4B0: is a sphere (x, y, z, radius) in the camera's view: its z (plus the camera's distance) and its x and
   y, each within the radius plus a margin (27.5 across, 37.5 up and down); 1 if so */
Sint32 obj_in_view(Float *box)
{
    Float a, r;

    a = box[2] + (Float)DAT_8c1e7e90->dist;
    if (a <= 0.0f) {
        a = -a;
    }
    r = box[3];
    if (r < a) {
        return 0;
    }
    a = box[0];
    if (a <= 0.0f) {
        a = -a;
    }
    if (r + 27.5f < a) {
        return 0;
    }
    a = box[1];
    if (a <= 0.0f) {
        a = -a;
    }
    if (r + 37.5f < a) {
        return 0;
    }
    return 1;
}

/* 8C08A528: the places of one of an object's bounds for a hit node (out: the centre's and the first part's),
   or 0 when it has no parts or none is in view (its places given back). A bounds of two or more parts has its
   centre's place first. Kind bit 0x100 skips the view test */
Uint8 obj_places(Sint32 kind, HitBounds *b, HitPlaces *out)
{
    if (b->parts == 0) {
        return 0;
    }
    if (b->n < 2) {
        out->centre = 0;
        obj_part_places(b, out);
        if ((kind & 0x100) == 0 && obj_in_view((Float *)out->first) == 0) {
            hit_place_next = hit_place_next - 1;
            return 0;
        }
    } else {
        calc_point_rot((NJS_POINT3 *)b->c, (NJS_POINT3 *)hit_place_next);
        hit_place_next->r = b->radius;
        if ((kind & 0x100) == 0 && obj_in_view((Float *)hit_place_next) == 0) {
            return 0;
        }
        out->centre = hit_place_next;
        hit_place_next = hit_place_next + 1;
        obj_part_places(b, out);
    }
    return 1;
}

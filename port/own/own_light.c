/* own_light.c: the chunk models' lights as the game sets them, and a point of the view put on the screen, the port's
   own (OWNLIB_PLAN.md), in place of match/src/nj_light.c and nj_3d_light.c.

   Two kinds of model each have one light of their own (the "Easy" and the "Simple" models: a direction, a strength
   and an ambient floor, a colour) and a set of up to six (the multi-light draws: each light on or off, a direction or
   a point with a reach, a colour; and the set's ambient). own_cnk.c and own_cnk_simple.c read them.

   A set is 48 words the library's start-up fills from the game's image (match/src/nj_system.c's nj_mat_a and
   nj_mat_b, which this file is given until the start-up is the port's own), laid out as the drawing reads it:
     words 0-17    each light's direction or place as the game gave it, three floats a light
     word 20       three bits a light: it is on, it is a point, it is the last
     words 21-23   the set's ambient
     from word 24  eight floats a light: its direction or place in the view (made by ...LightMatrices from the
                   current matrix), a point's far and near reach squared, its colour
   The calls number the lights from 1. */
#include "sdk.h"
#include "own_cnk.h"

extern Uint32 nj_mat_a[48], nj_mat_b[48];   /* the Easy models' set and the Simple models' */
extern Float _nj_lcolor_easy[4], _nj_lcolor_simple[4];

typedef struct { Float x, y, z, neg_inten, ambient; } LIGHT;
LIGHT nj_cnk_easy_light, nj_cnk_simple_light;

#define ON(k)       (1u << (3 * (k)))
#define POINT(k)    (2u << (3 * (k)))
#define LAST(k)     (4u << (3 * (k)))

/* ---- the single lights ---- */

void njCnkSetEasyLight(Float x, Float y, Float z)
{
    nj_cnk_easy_light.x = x, nj_cnk_easy_light.y = y, nj_cnk_easy_light.z = z;
}

void njCnkSetEasyLightIntensity(Float inten, Float ambient)
{
    nj_cnk_easy_light.neg_inten = -inten, nj_cnk_easy_light.ambient = ambient;
}

void njCnkSetEasyLightColor(Float r, Float g, Float b)
{
    _nj_lcolor_easy[1] = r, _nj_lcolor_easy[2] = g, _nj_lcolor_easy[3] = b;
}

void njCnkSetSimpleLight(Float x, Float y, Float z)
{
    nj_cnk_simple_light.x = x, nj_cnk_simple_light.y = y, nj_cnk_simple_light.z = z;
}

void njCnkSetSimpleLightIntensity(Float inten, Float ambient)
{
    nj_cnk_simple_light.neg_inten = -inten, nj_cnk_simple_light.ambient = ambient;
}

void njCnkSetSimpleLightColor(Float r, Float g, Float b)
{
    _nj_lcolor_simple[1] = r, _nj_lcolor_simple[2] = g, _nj_lcolor_simple[3] = b;
}

/* ---- a set ---- */

/* a set of n lights (0 to 6) as it starts: all on, the first a direction and the others points, the nth the last */
static void set_count(Uint32 *set, Int n)
{
    Uint32 f = 0;
    Int k;

    for (k = 0; k < n; k++)
        f |= ON(k) | (k > 0 ? POINT(k) : 0);
    set[20] = f | LAST(n > 0 ? n - 1 : 0);
}

/* light 1 to 6, or all six for 0, off or on */
static void set_switch(Uint32 *set, Int light, Int on)
{
    Uint32 bits = light == 0 ? ON(0) | ON(1) | ON(2) | ON(3) | ON(4) | ON(5) : ON(light - 1);

    if (on)
        set[20] |= bits;
    else
        set[20] &= ~bits;
}

static void set_ambient(Uint32 *set, Float r, Float g, Float b)
{
    Float *a = (Float *)set + 21;
    a[0] = r, a[1] = g, a[2] = b;
}

static void set_colour(Uint32 *set, Int light, Float r, Float g, Float b)
{
    Float *c = (Float *)set + 24 + 8 * (light - 1) + 5;
    c[0] = r, c[1] = g, c[2] = b;
}

/* the light's direction, or its place: which it is goes into its bits (a light numbered 0 has none) */
static void set_place(Uint32 *set, Int light, Float x, Float y, Float z, int point)
{
    Float *p = (Float *)set + 3 * (light - 1);

    p[0] = x, p[1] = y, p[2] = z;
    if (light >= 1) {
        if (point)
            set[20] |= POINT(light - 1);
        else
            set[20] &= ~POINT(light - 1);
    }
}

static void set_range(Uint32 *set, Int light, Float near, Float far)
{
    Float *r = (Float *)set + 24 + 8 * (light - 1) + 3;
    r[0] = far * far, r[1] = near * near;
}

/* every light up to the last, if on, into the view by the current matrix: a place as a point, a direction as one */
static void set_to_view(Uint32 *set)
{
    Uint32 f = set[20];
    Float *in = (Float *)set, *out = (Float *)set + 24;

    for (;; f >>= 3, in += 3, out += 8) {
        if (f & 1) {
            if (f & 2)
                njCalcPoint(0, (NJS_POINT3 *)in, (NJS_POINT3 *)out);
            else
                njCalcVector(0, (NJS_VECTOR *)in, (NJS_VECTOR *)out);
        }
        if (f & 4)
            return;
    }
}

void njCnkSetEasyMultiLight(Int num) { set_count(nj_mat_a, num); }
void njCnkSetEasyMultiLightSwitch(Int light, Int flag) { set_switch(nj_mat_a, light, flag); }
void njCnkSetEasyMultiAmbient(Float ar, Float ag, Float ab) { set_ambient(nj_mat_a, ar, ag, ab); }
void njCnkSetEasyMultiLightColor(Int light, Float lr, Float lg, Float lb) { set_colour(nj_mat_a, light, lr, lg, lb); }
void njCnkSetEasyMultiLightVectorEx(Int light, Float vx, Float vy, Float vz) { set_place(nj_mat_a, light, vx, vy, vz, 0); }
void njCnkSetEasyMultiLightPoint(Int light, Float x, Float y, Float z) { set_place(nj_mat_a, light, x, y, z, 1); }
void njCnkSetEasyMultiLightRange(Int light, Float nrange, Float frange) { set_range(nj_mat_a, light, nrange, frange); }
void njCnkSetEasyMultiLightMatrices(void) { set_to_view(nj_mat_a); }

void njCnkSetSimpleMultiLight(Int num) { set_count(nj_mat_b, num); }
void njCnkSetSimpleMultiLightSwitch(Int light, Int flag) { set_switch(nj_mat_b, light, flag); }
void njCnkSetSimpleMultiAmbient(Float ar, Float ag, Float ab) { set_ambient(nj_mat_b, ar, ag, ab); }
void njCnkSetSimpleMultiLightColor(Int light, Float lr, Float lg, Float lb) { set_colour(nj_mat_b, light, lr, lg, lb); }
void njCnkSetSimpleMultiLightVectorEx(Int light, Float vx, Float vy, Float vz) { set_place(nj_mat_b, light, vx, vy, vz, 0); }
void njCnkSetSimpleMultiLightPoint(Int light, Float x, Float y, Float z) { set_place(nj_mat_b, light, x, y, z, 1); }
void njCnkSetSimpleMultiLightRange(Int light, Float nrange, Float frange) { set_range(nj_mat_b, light, nrange, frange); }
void njCnkSetSimpleMultiLightMatrices(void) { set_to_view(nj_mat_b); }

/* ---- a point of the view on the screen ---- */

/* its screen x and y (always given), and 1 when it is within the clip: between the near and far planes and inside
   the clip's window */
Int njCalcScreen(NJS_POINT3 *p, Float *sx, Float *sy)
{
    Float depth = -p->z, inv = 1.0f / depth;
    Float x = p->x * inv * _nj_screen_.xad + _nj_screen_.cx;
    Float y = p->y * inv * _nj_screen_.yad + _nj_screen_.cy;

    *sx = x, *sy = y;
    return !(depth > _nj_clip_.f_clip) && !(_nj_clip_.n_clip > depth) && !(_nj_clip_.d[0].x > x) && !(x > _nj_clip_.d[0].y) &&
           !(_nj_clip_.d[1].x > y) && !(y > _nj_clip_.d[1].y);
}

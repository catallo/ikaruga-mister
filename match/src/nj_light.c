/* nj_light.c: Ninja's lights for the chunk models (njCnk*): one light of the Easy and of the Simple model (its direction
   or position, its intensity and ambient, its colour), the multi-light sets of the Easy and of the Simple model (up to
   six lights, each on or off, a direction or a point, with a colour; the set's ambient; the Matrices routine that turns
   the lights into view space), and njCalcScreen (a view-space point to the screen, and whether it is in the clip).

   A multi-light set is one block of the game's memory, laid out by byte offset from its start LS: nj_mat_a for the Easy
   model and nj_mat_b for the Simple one (0x120 bytes apart; njInitGlobal in nj_system.c copies their first 48 words from
   the disc). The offsets:
     0x00 + 12*i      light i's direction (a vector) or position (a point): x, y, z; lights 0 to 5 are the game's
     0x50             the flags: bit 3i = light i is on, bit 3i+1 = it is a point (0: a direction), bit 3i+2 = it is
                      the last light (the Matrices routine stops there)
     0x54             the set's ambient: r, g, b
     0x60 + 0x20*i   light i's direction or position in view space: x, y, z (written by the Matrices routine)
     0x74 + 0x20*i   light i's colour: r, g, b
   The calls number the lights from 1 (njCnkSet*MultiLightSwitch numbers them from 0 with 0 for all of them, through its
   table). Words of a light past the sixth overlap the flags and the next records, as in the game: the routines do not
   check. */
#include "sdk.h"

/* the Easy and the Simple multi-light sets (nj_system.c: 48 words each; they are 0x120 bytes apart) */
extern Uint32 nj_mat_a[48];                 /* 8C130A00 */
extern Uint32 nj_mat_b[48];                 /* 8C130B20 */

/* the single lights' colours (the SDK's): four floats, the first (1.0, set by the SDK) is not written here; the colour
   is words 1 to 3 */
extern Float _nj_lcolor_easy[4];            /* 8C0DA8A0 */
extern Float _nj_lcolor_simple[4];          /* 8C0DA8C0 */

/* a single light: its direction or position, minus its intensity (the intensity is stored negated), and the ambient.
   The Easy one is at 8C11EFBC, the Simple one at 8C11EFE0 */
typedef struct {
    Float x, y, z;
    Float neg_inten;
    Float ambient;
} NJ_CNK_LIGHT;

NJ_CNK_LIGHT nj_cnk_easy_light;             /* 8C11EFBC */
NJ_CNK_LIGHT nj_cnk_simple_light;           /* 8C11EFE0 */

/* 8C0D77A0 (Easy) and 8C0D77F8 (Simple): the flags of a set with n lights, n = 0 to 6, for njCnkSet*MultiLight */
Uint32 nj_mlight_preset_a[7] = { 0x4, 0x5, 0x39, 0x1D9, 0xED9, 0x76D9, 0x3B6D9 };
Uint32 nj_mlight_preset_b[7] = { 0x4, 0x5, 0x39, 0x1D9, 0xED9, 0x76D9, 0x3B6D9 };

/* 8C0D77BC (Easy) and 8C0D7814 (Simple): the on bit of light n (1 to 6); entry 0 is the on bits of all six lights */
Uint32 nj_mlight_bit_a[7] = { 0x9249, 0x1, 0x8, 0x40, 0x200, 0x1000, 0x8000 };
Uint32 nj_mlight_bit_b[7] = { 0x9249, 0x1, 0x8, 0x40, 0x200, 0x1000, 0x8000 };

/* a word or a float of a multi-light set LS at byte offset OFF */
#define SET_W(LS, OFF) (*(Uint32 *)((Uint8 *)(LS) + (OFF)))
#define SET_F(LS, OFF) (*(Float *)((Uint8 *)(LS) + (OFF)))

/* 8C04173C: njCnkSetEasyLight(x, y, z): the Easy single light's direction or position */
void njCnkSetEasyLight(Float x, Float y, Float z)
{
    nj_cnk_easy_light.x = x;
    nj_cnk_easy_light.y = y;
    nj_cnk_easy_light.z = z;
}

/* 8C04174A: njCnkSetEasyLightIntensity(inten, ambient): the intensity (stored negated) and the ambient */
void njCnkSetEasyLightIntensity(Float inten, Float ambient)
{
    nj_cnk_easy_light.neg_inten = -inten;
    nj_cnk_easy_light.ambient = ambient;
}

/* 8C041758: njCnkSetEasyLightColor(r, g, b): the Easy single light's colour */
void njCnkSetEasyLightColor(Float r, Float g, Float b)
{
    _nj_lcolor_easy[1] = r;
    _nj_lcolor_easy[2] = g;
    _nj_lcolor_easy[3] = b;
}

/* 8C0423F8: njCnkSetSimpleLight(x, y, z): the Simple single light's direction or position */
void njCnkSetSimpleLight(Float x, Float y, Float z)
{
    nj_cnk_simple_light.x = x;
    nj_cnk_simple_light.y = y;
    nj_cnk_simple_light.z = z;
}

/* 8C042406: njCnkSetSimpleLightIntensity(inten, ambient): the intensity (stored negated) and the ambient */
void njCnkSetSimpleLightIntensity(Float inten, Float ambient)
{
    nj_cnk_simple_light.neg_inten = -inten;
    nj_cnk_simple_light.ambient = ambient;
}

/* 8C042414: njCnkSetSimpleLightColor(r, g, b): the Simple single light's colour */
void njCnkSetSimpleLightColor(Float r, Float g, Float b)
{
    _nj_lcolor_simple[1] = r;
    _nj_lcolor_simple[2] = g;
    _nj_lcolor_simple[3] = b;
}

/* 8C03D954: njCnkSetEasyMultiLight(num): the set's flags become those of a set of num lights (0 to 6) */
void njCnkSetEasyMultiLight(Int num)
{
    SET_W(nj_mat_a, 0x50) = nj_mlight_preset_a[num];
}

/* 8C03D976: njCnkSetEasyMultiLightSwitch(light, flag): light 1 to 6 (0: all six) is turned off (flag 0) or on */
void njCnkSetEasyMultiLightSwitch(Int light, Int flag)
{
    if (flag == 0)
        SET_W(nj_mat_a, 0x50) &= ~nj_mlight_bit_a[light];
    else
        SET_W(nj_mat_a, 0x50) |= nj_mlight_bit_a[light];
}

/* 8C03D9AE: njCnkSetEasyMultiAmbient(ar, ag, ab): the set's ambient */
void njCnkSetEasyMultiAmbient(Float ar, Float ag, Float ab)
{
    SET_F(nj_mat_a, 0x54) = ar;
    SET_F(nj_mat_a, 0x58) = ag;
    SET_F(nj_mat_a, 0x5C) = ab;
}

/* 8C03D9BC: njCnkSetEasyMultiLightColor(light, lr, lg, lb): light's colour (its record at 0x74 + 0x20*(light - 1)) */
void njCnkSetEasyMultiLightColor(Int light, Float lr, Float lg, Float lb)
{
    SET_F(nj_mat_a, 0x74 + 0x20 * (light - 1)) = lr;
    SET_F(nj_mat_a, 0x78 + 0x20 * (light - 1)) = lg;
    SET_F(nj_mat_a, 0x7C + 0x20 * (light - 1)) = lb;
}

/* 8C03D9D4: njCnkSetEasyMultiLightVectorEx(light, vx, vy, vz): light's direction (its input at 12*(light - 1)) and
   its flag cleared to a direction. The shift by 3*(light - 1) of the point bit is the SH-4's shld: light 0 gives no bit. */
void njCnkSetEasyMultiLightVectorEx(Int light, Float vx, Float vy, Float vz)
{
    Sint32 n = light - 1;

    SET_F(nj_mat_a, 12 * n) = vx;
    SET_F(nj_mat_a, 12 * n + 4) = vy;
    SET_F(nj_mat_a, 12 * n + 8) = vz;
    SET_W(nj_mat_a, 0x50) &= ~(n >= 0 ? (2u << (3 * n)) : 0u);
}

/* 8C03DA56: njCnkSetEasyMultiLightMatrices(): every light up to the last one that is on is turned into view space by the
   current matrix: a point by njCalcPoint, a direction by njCalcVector (the matrix NULL: the current one) */
void njCnkSetEasyMultiLightMatrices(void)
{
    Uint32 f = SET_W(nj_mat_a, 0x50);
    Uint8 *in = (Uint8 *)nj_mat_a;
    Uint8 *out = (Uint8 *)nj_mat_a + 0x60;

    for (;;) {
        if (f & 1) {
            if (f & 2)
                njCalcPoint(0, (NJS_POINT3 *)in, (NJS_POINT3 *)out);
            else
                njCalcVector(0, (NJS_VECTOR *)in, (NJS_VECTOR *)out);
        }
        if (f & 4)
            break;
        in += 12;
        f >>= 3;
        out += 0x20;
    }
}

/* 8C043D1C: njCnkSetSimpleMultiLight(num): the Simple set's flags become those of a set of num lights (0 to 6) */
void njCnkSetSimpleMultiLight(Int num)
{
    SET_W(nj_mat_b, 0x50) = nj_mlight_preset_b[num];
}

/* 8C043D3E: njCnkSetSimpleMultiLightSwitch(light, flag): light 1 to 6 (0: all six) turned off (flag 0) or on */
void njCnkSetSimpleMultiLightSwitch(Int light, Int flag)
{
    if (flag == 0)
        SET_W(nj_mat_b, 0x50) &= ~nj_mlight_bit_b[light];
    else
        SET_W(nj_mat_b, 0x50) |= nj_mlight_bit_b[light];
}

/* 8C043D76: njCnkSetSimpleMultiAmbient(ar, ag, ab): the Simple set's ambient */
void njCnkSetSimpleMultiAmbient(Float ar, Float ag, Float ab)
{
    SET_F(nj_mat_b, 0x54) = ar;
    SET_F(nj_mat_b, 0x58) = ag;
    SET_F(nj_mat_b, 0x5C) = ab;
}

/* 8C043D84: njCnkSetSimpleMultiLightColor(light, lr, lg, lb): light's colour in the Simple set */
void njCnkSetSimpleMultiLightColor(Int light, Float lr, Float lg, Float lb)
{
    SET_F(nj_mat_b, 0x74 + 0x20 * (light - 1)) = lr;
    SET_F(nj_mat_b, 0x78 + 0x20 * (light - 1)) = lg;
    SET_F(nj_mat_b, 0x7C + 0x20 * (light - 1)) = lb;
}

/* 8C043D9C: njCnkSetSimpleMultiLightVectorEx(light, vx, vy, vz): light's direction in the Simple set, its flag cleared
   to a direction (as the Easy one: light 0 gives no bit) */
void njCnkSetSimpleMultiLightVectorEx(Int light, Float vx, Float vy, Float vz)
{
    Sint32 n = light - 1;

    SET_F(nj_mat_b, 12 * n) = vx;
    SET_F(nj_mat_b, 12 * n + 4) = vy;
    SET_F(nj_mat_b, 12 * n + 8) = vz;
    SET_W(nj_mat_b, 0x50) &= ~(n >= 0 ? (2u << (3 * n)) : 0u);
}

/* 8C043E1E: njCnkSetSimpleMultiLightMatrices(): the Simple set's lights up to the last one on, into view space by the
   current matrix (njCalcPoint for a point, njCalcVector for a direction) */
void njCnkSetSimpleMultiLightMatrices(void)
{
    Uint32 f = SET_W(nj_mat_b, 0x50);
    Uint8 *in = (Uint8 *)nj_mat_b;
    Uint8 *out = (Uint8 *)nj_mat_b + 0x60;

    for (;;) {
        if (f & 1) {
            if (f & 2)
                njCalcPoint(0, (NJS_POINT3 *)in, (NJS_POINT3 *)out);
            else
                njCalcVector(0, (NJS_VECTOR *)in, (NJS_VECTOR *)out);
        }
        if (f & 4)
            break;
        in += 12;
        f >>= 3;
        out += 0x20;
    }
}

/* 8C03C600: njCalcScreen(p, sx, sy): the view-space point p on the screen: *sx and *sy are its screen x and y (always set).
   Returns 1 when the point is in the clip: -p->z between the near and the far clip, and the screen x between d[0].x and
   d[0].y, the screen y between d[1].x and d[1].y; else 0. The screen is x = p->x / -p->z * xad + cx (y likewise, yad, cy). */
Int njCalcScreen(NJS_POINT3 *p, Float *sx, Float *sy)
{
    Float zn = -p->z;
    Float inv = 1.0f / zn;
    Float x = p->x * inv * _nj_screen_.xad + _nj_screen_.cx;
    Float y = p->y * inv * _nj_screen_.yad + _nj_screen_.cy;

    *sx = x;
    *sy = y;
    if (zn > _nj_clip_.f_clip)
        return 0;
    if (_nj_clip_.n_clip > zn)
        return 0;
    if (_nj_clip_.d[0].x > x)
        return 0;
    if (x > _nj_clip_.d[0].y)
        return 0;
    if (_nj_clip_.d[1].x > y)
        return 0;
    if (y > _nj_clip_.d[1].y)
        return 0;
    return 1;
}

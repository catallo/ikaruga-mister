/* stage2.c: stage 2's phases: the bank loads and frees its script calls at each point (the banks by name, bank_load_ex),
   its light and fog (set at the start, then faded over frames to the evening's and the night's), its music and
   opening wipe, and the start of the stage (mode 7: its sound bank, the fades, the stage's script). */
#include "sdk.h"
#include "task.h"
#include "sound.h"
#include "screen.h"
#include "script.h"
#include "demo.h"
#include "loader.h"
#include "light.h"
#include "fog.h"
#include "fog_lerp.h"
#include "wipe_fx.h"
#include "game.h"
#include "stage_bar.h"
#include "model.h"
#include "collide.h"
#include "wing.h"
#include "score.h"
#include "player_update.h"
#include "stage2.h"

extern Float rand_f(void);              /* 8C07954C: -1 to 1 */

extern LoadEntry PTR_8c0edcb4[];        /* 8C0EDCB4: OBJ00's table */
extern LoadEntry PTR_8c0edcf8[];        /* 8C0EDCF8: OBJ01 */
extern LoadEntry PTR_8c0ee050[];        /* 8C0EE050: BG00 */
extern LoadEntry PTR_8c0ee14c[];        /* 8C0EE14C: BG00B */
extern LoadEntry PTR_8c0ee0e8[];        /* 8C0EE0E8: BG01 */
extern LoadEntry PTR_8c0ede34[];        /* 8C0EDE34: BOSS */
#define SS ((Uint8 *)&stage_state_q)    /* the stage's state as bytes: the fog's values at 0x108 (FogState) */
#define SS_F(o) (*(Float *)&SS[o])

extern Sint32 stage2_table[];           /* 8C0E7BB8: the stage's script */
extern DemoHead DAT_8c0e7df0;           /* 8C0E7DF0: the attract's demonstration header */
extern void FUN_8c0a0ba0(void *work);   /* 8C0A0BA0: the wings' task update (another file; not named yet) */

/* 8C0A10D0: stage 2's wings, made at the stage's start: the wing task (update 8C0A0BA0, draw wing_draw, 0x150 bytes,
   list 2) with its sides (by the scores when the mode is 3: the lower score's wing is side 0; otherwise both sides are
   on, or off by the practice flags), then both ships' flags, the players' direction bits and the stage's flags set */
void stage2_wings_start(void)
{
    Wing *w;

    w = (Wing *)task_create(FUN_8c0a0ba0, (void (*)(void *))wing_draw, 0x150, 2);
    if (w != 0) {
        w->state = 0;
        w->frame = 0;
        if (DAT_8c174e4c == 3) {
            if (score_total[0] < score_total[1]) {
                w->side[0] = 1;
                w->side[1] = 0;
            } else {
                w->side[0] = 0;
                w->side[1] = 1;
            }
        } else {
            w->side[0] = -1;
            w->side[1] = -1;
            if ((DAT_8c174e4c & 1) != 0) {
                w->side[0] = 0;
            }
            if ((DAT_8c174e4c & 2) != 0) {
                w->side[1] = 0;
            }
        }
        w->flare_a[0] = 0;
        w->flare_a[1] = 0;
    }
    ships_q[0]->flags0 |= 0x02;
    player_dir_q[0] &= 0x8F;
    player_dir_q[1] &= 0x8F;
    ships_q[0]->flags0 |= 0x08;
    ships_q[0]->flags0 |= 0x20;
    ships_q[1]->flags0 |= 0x02;
    player_dir_q[2] &= 0x8F;
    player_dir_q[3] &= 0x8F;
    ships_q[1]->flags0 |= 0x08;
    ships_q[1]->flags0 |= 0x20;
    DAT_8c174e50 = 3;
    stage_state_q.flags[6] |= 0x02;
    stage_state_q.flags[6] |= 0x08;
}

/* 8C0A1208: stage 2's OBJ00 bank (bank 2) by name */
void stage2_load_obj00(Sint32 async)
{
    bank_load_ex(async, "S02_OBJ00", 2, PTR_8c0edcb4);
}

/* 8C0A1220: OBJ01 (bank 3) */
void stage2_load_obj01(Sint32 async)
{
    bank_load_ex(async, "S02_OBJ01", 3, PTR_8c0edcf8);
}

/* 8C0A1238: BG00 (bank 4) */
void stage2_load_bg00(Sint32 async)
{
    bank_load_ex(async, "S02_BG00", 4, PTR_8c0ee050);
}

/* 8C0A1250: BG00B (bank 5) */
void stage2_load_bg00b(Sint32 async)
{
    bank_load_ex(async, "S02_BG00B", 5, PTR_8c0ee14c);
}

/* 8C0A1268: BG01 (bank 6) */
void stage2_load_bg01(Sint32 async)
{
    bank_load_ex(async, "S02_BG01", 6, PTR_8c0ee0e8);
}

/* 8C0A1280: the boss's bank (bank 4: BG00's place) */
void stage2_load_boss(Sint32 async)
{
    bank_load_ex(async, "S02_BOSS", 4, PTR_8c0ede34);
}

/* 8C0A1298: the first banks, at once: OBJ00, BG00, BG00B, OBJ01, BG01 */
void stage2_load_first(void)
{
    stage2_load_obj00(0);
    stage2_load_bg00(0);
    stage2_load_bg00b(0);
    stage2_load_obj01(0);
    stage2_load_bg01(0);
}

/* 8C0A12D4: frees bank 4 (BG00) */
void stage2_free_bg00(void)
{
    bank_free(4);
}

/* 8C0A12E0: BG00B at once */
void stage2_load_bg00b_now(void)
{
    stage2_load_bg00b(0);
}

/* 8C0A12EC: frees bank 5 (BG00B) */
void stage2_free_bg00b(void)
{
    bank_free(5);
}

/* 8C0A12F8: OBJ00, OBJ01 and BG01 at once */
void stage2_load_late(void)
{
    stage2_load_obj00(0);
    stage2_load_obj01(0);
    stage2_load_bg01(0);
}

/* 8C0A1320: frees banks 2 and 3 (OBJ00, OBJ01) */
void stage2_free_obj(void)
{
    bank_free(2);
    bank_free(3);
}

/* 8C0A1338: BG01 at once, then the boss bank in the background */
void stage2_load_boss_bank(void)
{
    stage2_load_bg01(0);
    stage2_load_boss(1);
}

/* 8C0A1354: the stage's first light (angles 0xC000, 0; ambient colour 0.3, 0.48, 0.5) and fog (colour 128, 180, 205;
   range -100 to -800; fade 0.5), its table mode and on */
void stage2_env_start(void)
{
    light.ax = 0xC000;
    light.ay = 0;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.3f;
    light.ag = 0.48f;
    light.ab = 0.5f;
    SS[0x108] = 0x80;
    SS[0x109] = 0xB4;
    SS[0x10A] = 0xCD;
    SS_F(0x10C) = -100.0f;
    SS_F(0x110) = -800.0f;
    SS_F(0x114) = 0.0f;
    fog_range(SS_F(0x10C), SS_F(0x110));
    fog_color(SS[0x108], SS[0x109], SS[0x10A]);
    fog_fade_set(SS_F(0x114));
    fog_mode = 0;
    fog_on = 1;
}

/* 8C0A149C: the fog faded to colour 128, 180, 205, range -100 to -600, over 360 frames (Ghidra splits the routine at
   8C0A14A0) */
void stage2_fog_dusk(void)
{
    Float to[6];

    to[0] = 128.0f;
    to[1] = 180.0f;
    to[2] = 205.0f;
    to[3] = -100.0f;
    to[4] = -600.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 360);
}

/* 8C0A1500: the fog faded to colour 128, 180, 205, range -100 to -1500, over 60 frames (split at 8C0A1504) */
void stage2_fog_dusk_far(void)
{
    Float to[6];

    to[0] = 128.0f;
    to[1] = 180.0f;
    to[2] = 205.0f;
    to[3] = -100.0f;
    to[4] = -1500.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 60);
}

/* 8C0A155C: the light faded to angles 0x9900, 0x4000 and the evening's colours, over 300 frames */
void stage2_light_dusk(void)
{
    LightSet to;

    to.ax = 0x9900;
    to.ay = 0x4000;
    to.r = 1.0f;
    to.g = 1.0f;
    to.b = 1.0f;
    to.inten = 1.0f;
    to.ambient = 0.25f;
    to.mr = 1.0f;
    to.mg = 0.5f;
    to.mb = 0.3f;
    to.ar = 0.4f;
    to.ag = 0.58f;
    to.ab = 0.6f;
    light_fade_to(&to, 300);
}

/* 8C0A15FC: the fog faded to colour 128, 170, 205, range -100 to -1500, over 300 frames (split at 8C0A1600) */
void stage2_fog_night(void)
{
    Float to[6];

    to[0] = 128.0f;
    to[1] = 170.0f;
    to[2] = 205.0f;
    to[3] = -100.0f;
    to[4] = -1500.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 300);
}

/* 8C0A1660: the evening's light (angles 0x9900, 0x4000) and fog (colour 128, 170, 205; range -100 to -1500; fade 0.5)
   set at once, its table mode and on */
void stage2_env_night(void)
{
    light.ax = 0x9900;
    light.ay = 0x4000;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 0.5f;
    light.mb = 0.3f;
    light.ar = 0.4f;
    light.ag = 0.58f;
    light.ab = 0.6f;
    SS[0x108] = 0x80;
    SS[0x109] = 0xAA;
    SS[0x10A] = 0xCD;
    SS_F(0x10C) = -100.0f;
    SS_F(0x110) = -1500.0f;
    SS_F(0x114) = 0.5f;
    fog_range(SS_F(0x10C), SS_F(0x110));
    fog_color(SS[0x108], SS[0x109], SS[0x10A]);
    fog_fade_set(SS_F(0x114));
    fog_mode = 0;
    fog_on = 1;
}

/* 8C0A17C0: the stage's music: sound 3 first (waiting, unless it is the attract), then 0x10B */
void stage2_music(void)
{
    if (g_attract_q == 0) {
        snd_midi_play_wait(0, 3);
    }
    snd_midi_play(0, 0x10B);
}

/* 8C0A17F4: the music's volume down to -127 over 10000 */
void stage2_music_quiet(void)
{
    snd_midi_vol(0, -127, 10000);
}

/* 8C0A1808: the boss's music (sound 0x3a) */
void stage2_music_boss(void)
{
    snd_midi_play(0, 0x3A);
}

/* 8C0A1814: the opening wipe: wipe_create 4 << 16 */
void stage2_wipe(void)
{
    wipe_create(0x40000);
}

/* 8C0A1824: mode 7, stage 2: its sound bank, the screen dark (fade_set) and a fade in of 90 frames; the next scene is 8
   (12 when DAT_8c174e40 is set); the stage's script begins; in the attract the stage's demonstration starts,
   otherwise the practice flags clear the two bits of DAT_8c174e34 */
Sint32 stage2_start(void)
{
    sfx_bank_load_q("SFX_ST02.BIN", 1);
    fade_set(0xFF, 0, 0, 0);
    fade_start(0, 0, 0, 0, 90);
    stage_begin_q(stage2_table);
    if (DAT_8c174e40 == 0) {
        stage_state_q.next_mode = 8;
    } else {
        stage_state_q.next_mode = 12;
    }
    if (g_attract_q == 0) {
        if ((DAT_8c174e4c & 1) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFE;
        }
        if ((DAT_8c174e4c & 2) != 0) {
            DAT_8c174e34 = DAT_8c174e34 & 0xFD;
        }
    } else {
        demo_start(&DAT_8c0e7df0);
    }
    DAT_8c174e50 = 0;
    return 0;
}

/* 8C0A1900: two HUD points of the stage's effects, in the slot i (12 bytes each) of the table at base: the first
   turned from a random place (x in -18.75..-1.25, y 0..4, z 0..4), placed at slot +0xE4; the second, at (-18.75, 5, 0),
   at slot +0xFC */
void stage2_hud_pair_a(Uint8 *base, Uint8 i)
{
    Float p[3];
    Uint8 *s;

    p[0] = rand_f() * 17.5f - 18.75f;
    p[1] = rand_f() * 4.0f;
    p[2] = rand_f() * 4.0f;
    s = base + 12 * i;
    hud_point_turn((NJS_POINT3 *)p, (NJS_POINT3 *)(s + 0xE4));
    p[0] = -18.75f;
    p[1] = 5.0f;
    p[2] = 0.0f;
    hud_point_turn((NJS_POINT3 *)p, (NJS_POINT3 *)(s + 0xFC));
}

/* 8C0A19A8: part A0 (the object's slot 0): its hit object (+0x2D4) added to list 3, and its HUD pair (slot 0) when its flag
   +0x94 is set */
void stage2_part_a0_hit(Uint8 *obj)
{
    hit_list_add(3, (HitObj *)(obj + 0x2D4));
    if (obj[0x94] != 0) {
        stage2_hud_pair_a(obj, 0);
    }
}

/* 8C0A19F4: part A0's draw: its matrix (+0x4E8); when its flag +0x94 is 1 or 2 it is turned (its place +0x9C, angles
   +0xCC, +0xD0, +0xD4), 3 draws nothing; then its model (frame +0x150, id 0x40006, nodes +0x360) */
void stage2_part_a0_draw(Uint8 *obj)
{
    Uint8 flag;

    njSetMatrix(0, (Float (*)[16])(obj +0x4E8));
    flag = obj[0x94];
    if (flag != 0) {
        if (flag == 1 || flag == 2) {
            njTranslateEx((NJS_VECTOR *)(obj + 0x9C));
            njRotateY(0, *(Sint32 *)(obj + 0xD0));
            njRotateX(0, *(Sint32 *)(obj + 0xCC));
            njRotateZ(0, *(Sint32 *)(obj + 0xD4));
        } else if (flag == 3) {
            return;
        }
    }
    model_draw_nodes_motion(*(Float *)(obj + 0x150), 1, 0x40006, *(ModelNode **)(obj + 0x360), obj, 0);
}

/* 8C0A1AA8: part A1 (slot 1): its hit object (+0x314) in list 3 and its HUD pair (slot 1) when its flag +0x95 is set,
   both drawn mirrored (njScale -1, 1, 1) */
void stage2_part_a1_hit(Uint8 *obj)
{
    njPushMatrixEx();
    njScale(0, -1.0f, 1.0f, 1.0f);
    hit_list_add(3, (HitObj *)(obj + 0x314));
    if (obj[0x95] != 0) {
        stage2_hud_pair_a(obj, 1);
    }
    njPopMatrixEx();
}

/* 8C0A1B20: part A1's draw: its matrix (+0x528); flag +0x95 1 or 2 turns it (place +0xA8, angles +0xD8, +0xDC, +0xE0),
   3 draws nothing; then its model (frame +0x154, id 0x40007, nodes +0x364) */
void stage2_part_a1_draw(Uint8 *obj)
{
    Uint8 flag;

    njSetMatrix(0, (Float (*)[16])(obj +0x528));
    flag = obj[0x95];
    if (flag != 0) {
        if (flag == 1 || flag == 2) {
            njTranslateEx((NJS_VECTOR *)(obj + 0xA8));
            njRotateY(0, *(Sint32 *)(obj + 0xDC));
            njRotateX(0, *(Sint32 *)(obj + 0xD8));
            njRotateZ(0, *(Sint32 *)(obj + 0xE0));
        } else if (flag == 3) {
            return;
        }
    }
    model_draw_nodes_motion(*(Float *)(obj + 0x154), 1, 0x40007, *(ModelNode **)(obj + 0x364), obj, 0);
}

/* 8C0A1BD4: the same pair for the other effect: the random point (x in -3.75..3.75, y 0..4, z 0..4) at slot +0x64,
   the second (-3.75, 5, 0) at slot +0x7C */
void stage2_hud_pair_b(Uint8 *base, Uint8 i)
{
    Float p[3];
    Uint8 *s;

    p[0] = rand_f() * 7.5f - 3.75f;
    p[1] = rand_f() * 4.0f;
    p[2] = rand_f() * 4.0f;
    s = base + 12 * i;
    hud_point_turn((NJS_POINT3 *)p, (NJS_POINT3 *)(s + 100));
    p[0] = -3.75f;
    p[1] = 5.0f;
    p[2] = 0.0f;
    hud_point_turn((NJS_POINT3 *)p, (NJS_POINT3 *)(s + 124));
}

/* 8C0A1C74: part B0: its hit object (+0x254) in list 3, and its HUD pair (slot 0, the other effect) when its flag +0x14
   is set */
void stage2_part_b0_hit(Uint8 *obj)
{
    hit_list_add(3, (HitObj *)(obj + 0x254));
    if (obj[0x14] != 0) {
        stage2_hud_pair_b(obj, 0);
    }
}

/* 8C0A1CC0: part B0's draw: its matrix (+0x468); flag +0x14 1 or 2 turns it (place +0x1C, angles +0x4C, +0x50, +0x54),
   3 draws nothing; then its model (frame +0x148, id 0x40004, nodes +0x358) */
void stage2_part_b0_draw(Uint8 *obj)
{
    Uint8 flag;

    njSetMatrix(0, (Float (*)[16])(obj +0x468));
    flag = obj[0x14];
    if (flag != 0) {
        if (flag == 1 || flag == 2) {
            njTranslateEx((NJS_VECTOR *)(obj + 0x1C));
            njRotateY(0, *(Sint32 *)(obj + 0x50));
            njRotateX(0, *(Sint32 *)(obj + 0x4C));
            njRotateZ(0, *(Sint32 *)(obj + 0x54));
        } else if (flag == 3) {
            return;
        }
    }
    model_draw_nodes_motion(*(Float *)(obj + 0x148), 1, 0x40004, *(ModelNode **)(obj + 0x358), obj, 0);
}

/* 8C0A1D70: part B1: its hit object (+0x294) in list 3 and its HUD pair (slot 1) when its flag +0x15 is set, both drawn
   mirrored (njScale -1, 1, 1) */
void stage2_part_b1_hit(Uint8 *obj)
{
    njPushMatrixEx();
    njScale(0, -1.0f, 1.0f, 1.0f);
    hit_list_add(3, (HitObj *)(obj + 0x294));
    if (obj[0x15] != 0) {
        stage2_hud_pair_b(obj, 1);
    }
    njPopMatrixEx();
}

/* 8C0A1DE8: part B1's draw: its matrix (+0x4A8); flag +0x15 1 or 2 turns it (place +0x28, angles +0x58, +0x5C, +0x60),
   3 draws nothing; then its model (frame +0x14C, id 0x40005, nodes +0x35C) */
void stage2_part_b1_draw(Uint8 *obj)
{
    Uint8 flag;

    njSetMatrix(0, (Float (*)[16])(obj +0x4A8));
    flag = obj[0x15];
    if (flag != 0) {
        if (flag == 1 || flag == 2) {
            njTranslateEx((NJS_VECTOR *)(obj + 0x28));
            njRotateY(0, *(Sint32 *)(obj + 0x5C));
            njRotateX(0, *(Sint32 *)(obj + 0x58));
            njRotateZ(0, *(Sint32 *)(obj + 0x60));
        } else if (flag == 3) {
            return;
        }
    }
    model_draw_nodes_motion(*(Float *)(obj + 0x14C), 1, 0x40005, *(ModelNode **)(obj + 0x35C), obj, 0);
}

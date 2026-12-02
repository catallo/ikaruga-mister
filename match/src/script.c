/* script.c: the stage: its state, the chain and the power gauge, the stage script engine (NOTES.md, "Stage
   scripts"), the stage task and the stage's start */
#include "sdk.h"
#include <stdio.h>
#include <string.h>
#include "task.h"
#include "path.h"
#include "main.h"
#include "game.h"
#include "screen.h"
#include "sound.h"
#include "sprite2d.h"
#include "text.h"
#include "todo.h"
#include "script.h"

/* 8C074D0C, sscanf in names_sdk.tsv, is sprintf: it hands its arguments to _fmtout with memory as the output */
#define stage stage_state_q

extern Uint8 DAT_8c174e20;          /* not 0: the end of a stage goes back to the title (scene 2) */
void FUN_8c082514(Sint32 pl, Sint32 points);    /* adds to a player's score */
void FUN_8c082624(void);
void FUN_8c082644(void);
void FUN_8c08260c(void);
void FUN_8c089c7c(Sint32 pl);       /* the power gauge passed a ten */
Sint32 FUN_8c0801bc(Sint32 pl);     /* not 0: the player may join (a credit) */
void FUN_8c0825dc(Sint32 pl);
void FUN_8c080a74(Sint32 pl);
void FUN_8c080370(Sint32 a);
void *FUN_8c080058(Float value, Uint8 flags, Uint8 *busy, Float *to, Uint32 frames);  /* tween_float_start (tween.c), its order: on the SH-4 the float travels apart from the rest, so the order did not show; natively it does */
void *FUN_8c07ff14(Uint8 flags, Uint8 *busy, Sint32 *to, Sint32 value, Uint32 frames);
void FUN_8c090740(void);
void FUN_8c08eea8(Sint32 a);
void FUN_8c08eeb4(void);
void FUN_8c08abbc(void);
void player_create_q(Sint32 pl);
void FUN_8c088004(void);
void FUN_8c08705c(Sint32 pl);
void FUN_8c08654c(Sint32 pl);
void stage_hud_create_q(void);
void FUN_8c085b58(void);
void stage_cam_create_q(NJS_POINT3 *pos);
Uint32 rand16(void);
/* CodeWarrior's run-time division (what % compiles to; written out because tools/matchcheck.py does not yet
   resolve the compiler's own reference to them) */
Uint32 __l_modu(Uint32 a, Uint32 b);
Sint32 __l_mods(Sint32 a, Sint32 b);

typedef void (*TaskFn)(void *);
#define ALPHA(c) (((Uint8 *)&(c))[3])

ScriptOp script_ops[27] = {
    script_op00, script_op01, script_op02, script_op03, script_op04, script_op05, script_op06, script_op07,
    script_op08, script_op09, script_op0a, script_op0b, script_op0c, script_op0d, script_op0e, script_op0f,
    script_op10, script_op11, script_op12, script_op13, script_op14, script_op15, script_op16, script_op17,
    script_op18, script_op19, script_op1a,
};

/* 8C082690: the chain popup's draw: on its first frame it takes its place on the screen (kept inside it);
   then the "chain n" sprite (or "max", scaled) with its glow, and the bonus under it */
void chain_popup_draw(ChainPopup *p)
{
    NJS_POINT3 v, a, c;             /* v: the matrix origin's place; a, c: the places of the rest and of the glow.
                                       a and c are passed as SpritePos with no scale (flag bit 1 clear: the draw does
                                       not read it): the game passes what follows them in its frame, which is
                                       leftover. The declaration order puts the locals as the game's frame has them
                                       (b 0, c 20, a 32, v 44), so that leftover is the same */
    SpritePos b;                    /* the max sprite's place, with its scale */
    Uint32 flags;
    Uint8 i;

    if (p->state == 0) {
        njPushMatrixEx();
        njTranslate(0, p->x, p->y, p->z - (Float)DAT_8c1e7e90->dist);
        njGetTranslation(0, &v);
        njCalcScreen(&v, &p->x, &p->y);
        njPopMatrixEx();
        if (p->x < 32.0f) p->x = 32.0f;
        else if (p->x > 608.0f) p->x = 608.0f;
        if (p->sprite == 0x1130F) {
            if (p->y < 64.0f) p->y = 64.0f;
            else if (p->y > 416.0f) p->y = 416.0f;
        } else {
            if (p->y < 48.0f) p->y = 48.0f;
            else if (p->y > 432.0f) p->y = 432.0f;
        }
        p->z = 1.0016f;
        p->state++;
    } else if (p->state == 1) {
        ALPHA(draw_color_a) = p->alpha;
        a.x = (p->y - 240.0f) + 320.0f;
        a.y = 240.0f - (p->x - 320.0f);
        a.x += p->dx;
        a.y -= 6.0f;
        a.z = 1.0016f;
        flags = 0x2082000C;
        if (p->sprite == 0x1130F) {
            b.x = a.x;
            b.y = a.y;
            b.z = a.z;
            b.sx = b.sy = p->scale;
            sprite_draw_pos(0x2082000E, p->sprite, &b, 0);
            flags |= 0x01000000;
            if ((p->frames & 2) == 0 && p->alpha == 0xFF)
                sprite_draw_pos(flags | 2, p->sprite, &b, 0);
        } else {
            sprite_draw_pos(flags, p->sprite, (SpritePos *)&a, 0);
            c.x = a.x;
            c.y = a.y;
            c.z = 1.0017f;
            a.x = (p->dx2 - p->dx) + a.x;
            sprite_draw_pos(0x2082000C, 0x1130A, (SpritePos *)&a, 0);
            flags |= 0x01000000;
            if (p->glow != 0) {
                ALPHA(draw_color_a) = p->glow;
                sprite_draw_pos(flags, p->sprite, (SpritePos *)&c, 0);
                c.x = a.x;
                sprite_draw_pos(flags, 0x1130A, (SpritePos *)&c, 0);
                ALPHA(draw_color_a) = p->alpha;
            }
        }
        a.x = (p->y - 240.0f) + 320.0f;
        a.x += p->text_dx;
        a.y += 12.0f;
        for (i = 0; i < p->digits; i++) {
            sprite_draw_pos(0x2000000C, p->text[i] + 0x112D0, (SpritePos *)&a, 0);
            a.x += 11.0f;
        }
    }
}

/* 8C082A30: the chain popup's update: the glow fades, the popup drifts, the max sprite shrinks; after 32 frames
   it fades out and ends */
void chain_popup_update(ChainPopup *p)
{
    if (p->state == 1) {
        if (p->glow > 16) p->glow -= 16;
        else p->glow = 0;
        p->x += 0.5f;
        if (p->sprite == 0x1130F && p->scale > 0.825f) {
            p->scale -= 0.025f;
            p->dx += 1.6f;
        }
        if (p->frames > 32) {
            if (p->alpha > 32) p->alpha -= 32;
            else {
                task_end(p);
                return;
            }
        }
        p->frames++;
    }
}

/* 8C082AF8: a chain made: its bonus (100 << (chain - 1), the ninth on 25600) to the player's score, its popup
   at pos and its voice */
void chain_popup_create(Sint32 pl, NJS_POINT3 *pos)
{
    ChainPopup *p;
    Uint16 n;
    Sint32 bonus;

    p = task_create((TaskFn)chain_popup_update, (TaskFn)chain_popup_draw, sizeof(ChainPopup), 5);
    if (p == 0) return;
    ((Task *)p - 1)->level = 0x81;
    p->x = pos->x;
    p->y = pos->y;
    p->z = pos->z;
    p->sx = p->sy = 0.5f;
    p->alpha = p->glow = 0xFF;
    p->state = p->frames = 0;
    p->scale = 1.0f;
    n = stage.chain_count[(Uint8)pl];
    if (n >= 9) {
        p->sprite = 0x1130F;
        p->dx = -64.0f;
        p->dx2 = -8.0f;
        n = 9;
    } else {
        p->sprite = n + 0x11300;
        p->dx = -40.0f;
        p->dx2 = -24.0f;
    }
    bonus = (1 << (n - 1)) * 100;
    FUN_8c082514(pl, bonus);
    sscanf(p->text, "%d", bonus);
    p->digits = strlen(p->text);
    p->text_dx = (Float)(p->digits * 11);
    p->text_dx *= -0.5f;
    if (n == 9) snd_midi_play(0, __l_modu(rand16(), 3) + 37);
    else snd_midi_play(0, n + 27);
}

/* 8C082CA0: a kill of colour 1 or 2 for the chain: three of one colour in a row make a chain (the popup at
   pos); another colour starts again */
void chain_add(Uint8 pl, Uint8 colour, NJS_POINT3 *pos)
{
    Uint8 last, kills;

    if (colour == 1 || colour == 2) {
        last = stage.chain[pl] >> 4;
        kills = stage.chain[pl] & 15;
        if (kills == 3) last = 0;
        if (last == 0) {
            last = colour;
            kills = 1;
        } else if (colour == last) {
            kills++;
            if (kills == 3) {
                stage.chains[pl]++;
                stage.chain_count[pl]++;
                if (stage.chain_count[pl] > stage.chain_max[pl]) stage.chain_max[pl] = stage.chain_count[pl];
                chain_popup_create(pl, pos);
            }
        } else {
            stage.chain_count[pl] = 0;
            last = colour;
            kills = 1;
        }
        stage.chain[pl] = last << 4 | kills;
    }
}

/* 8C082D60: a player's chain back to none */
void chain_reset(Uint8 pl)
{
    stage.chain[pl] = 0;
    stage.chain_count[pl] = 0;
}

/* 8C082D78: n bullets absorbed: n * 100 points, the sound, and n more in the gauge (to 120, "max" said there);
   passing a ten gives a stock of the release */
void power_add(Uint8 pl, Uint8 n)
{
    Uint8 rem;

    FUN_8c082514(pl, n * 100);
    snd_shot_play(&DAT_8c1e7e88[pl]->pos, 5);
    if (stage.flags[7] == 0 && stage.power[pl] != 120) {
        rem = __l_mods(stage.power[pl], 10);
        stage.power[pl] += n;
        if (stage.power[pl] >= 120) {
            stage.power[pl] = 120;
            snd_midi_play(0, 43);
        }
        if (rem + n >= 10) FUN_8c089c7c(pl);
    }
}

/* 8C082E28: n taken from a player's gauge (not below 0) */
void power_sub(Uint8 pl, Uint8 n)
{
    if (U8(stage.power[pl]) > n) stage.power[pl] -= n;
    else stage.power[pl] = 0;
}

/* 8C082E4C: op 0x00: stop (the script waits here for ever) */
Sint32 script_op00(StageTask *w)
{
    return 0;
}

/* 8C082E50: op 0x01 PATH: the stage's path (the last one freed) */
Sint32 script_op01(StageTask *w)
{
    if (w->path != 0) path_free(w->path);
    w->path = path_open((PathKey *)w->pc[1]);
    return 2;
}

/* 8C082E7C: op 0x02: one more event running */
Sint32 script_op02(StageTask *w)
{
    stage.flags[0]++;
    return 1;
}

/* 8C082E94: op 0x03: wait until no event runs, then count it */
Sint32 script_op03(StageTask *w)
{
    if (U8(stage.flags[0]) != 0) return 0;
    stage.waits++;
    return 1;
}

/* 8C082EBC: op 0x04 FLAG: wait until flag FLAG is clear */
Sint32 script_op04(StageTask *w)
{
    if (stage.flags[w->pc[1]] != 0) return 0;
    return 2;
}

/* 8C082EDC: op 0x05 P: wait until the stage reaches P */
Sint32 script_op05(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    return 2;
}

/* 8C082F08: op 0x06: the next section */
Sint32 script_op06(StageTask *w)
{
    stage.section++;
    stage.waits = 0;
    return 1;
}

/* 8C082F28: op 0x07: the end of the stage: the next scene (the title if DAT_8c174e20 is set) */
Sint32 script_op07(StageTask *w)
{
    if (U8(DAT_8c174e20) != 0) {
        snd_stop_all();
        DAT_8c174e4c = 0;
        g_mode = 2;
    } else {
        if (U8(g_mode_prev) == 11) FUN_8c082644();
        g_mode = stage.next_mode;
    }
    stage.section = 0;
    return 1;
}

/* 8C082F90: op 0x08 F: calls F() */
Sint32 script_op08(StageTask *w)
{
    ((void (*)(void))w->pc[1])();
    return 2;
}

/* 8C082FA4: op 0x09 F A: calls F(A) */
Sint32 script_op09(StageTask *w)
{
    Sint32 *pc = w->pc;

    ((void (*)(Sint32))pc[1])(pc[2]);
    return 3;
}

/* 8C082FB8: op 0x0A F A B: calls F(A, B) */
Sint32 script_op0a(StageTask *w)
{
    Sint32 *pc = w->pc;

    ((void (*)(Sint32, Sint32))pc[1])(pc[2], pc[3]);
    return 4;
}

/* 8C082FCC: op 0x0B F A B C: calls F(A, B, C) */
Sint32 script_op0b(StageTask *w)
{
    Sint32 *pc = w->pc;

    ((void (*)(Sint32, Sint32, Sint32))pc[1])(pc[2], pc[3], pc[4]);
    return 5;
}

/* 8C082FE4: op 0x0C F A B C D: calls F(A, B, C, D) */
Sint32 script_op0c(StageTask *w)
{
    Sint32 *pc = w->pc;

    ((void (*)(Sint32, Sint32, Sint32, Sint32))pc[1])(pc[2], pc[3], pc[4], pc[5]);
    return 6;
}

/* 8C082FFC: op 0x0D P ...: at P, op 0x08 */
Sint32 script_op0d(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op08(w);
}

/* 8C083038: op 0x0E P ...: at P, op 0x09 */
Sint32 script_op0e(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op09(w);
}

/* 8C083074: op 0x0F P ...: at P, op 0x0A */
Sint32 script_op0f(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op0a(w);
}

/* 8C0830B0: op 0x10 P ...: at P, op 0x0B */
Sint32 script_op10(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op0b(w);
}

/* 8C0830EC: op 0x11 P ...: at P, op 0x0C */
Sint32 script_op11(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op0c(w);
}

/* 8C083128: op 0x12 A N: the float at A = N * 0.0001 */
Sint32 script_op12(StageTask *w)
{
    *(Float *)w->pc[1] = (Float)w->pc[2] * 0.0001f;
    return 3;
}

/* 8C083144: op 0x13 P ...: at P, op 0x12 */
Sint32 script_op13(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op12(w);
}

/* 8C083180: op 0x14 FLAG A N FRAMES: the float at A goes to N * 0.0001 in FRAMES frames (a task, which holds
   flag FLAG while it runs); waits a frame if the task cannot be made */
Sint32 script_op14(StageTask *w)
{
    Sint32 *pc = w->pc;

    if (FUN_8c080058((Float)pc[3] * 0.0001f, 0x80, &stage.flags[pc[1]], (Float *)pc[2], pc[4]) != 0) return 5;
    return 0;
}

/* 8C0831C4: op 0x15 P ...: at P, op 0x14 */
Sint32 script_op15(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op14(w);
}

/* 8C083200: op 0x16 A N: the integer at A = N */
Sint32 script_op16(StageTask *w)
{
    *(Sint32 *)w->pc[1] = w->pc[2];
    return 3;
}

/* 8C08320C: op 0x17 P ...: at P, op 0x16 */
Sint32 script_op17(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op16(w);
}

/* 8C083248: op 0x18 FLAG A N FRAMES: as op 0x14, for the integer at A going to N */
Sint32 script_op18(StageTask *w)
{
    Sint32 *pc = w->pc;

    if (FUN_8c07ff14(0x80, &stage.flags[pc[1]], (Sint32 *)pc[2], pc[3], pc[4]) != 0) return 5;
    return 0;
}

/* 8C083280: op 0x19 P ...: at P, op 0x18 */
Sint32 script_op19(StageTask *w)
{
    if (stage.pos < (Float)w->pc[1] * 0.0001f) return 0;
    w->pc++;
    return script_op18(w);
}

/* 8C0832BC: the brake's update: from where it begins, the scroll slows to a stop */
void stage_brake_update(StageBrake *b)
{
    if (stage.pos >= b->at) {
        stage.speed_to = 0.0f;
        stage.accel = b->accel;
        task_end(b);
    }
}

/* 8C0832F0: a brake: the stage's scroll is to stop at to, slowing by accel a frame */
StageBrake *stage_brake_create(Float to, Float accel)
{
    StageBrake *b;

    b = task_create((TaskFn)stage_brake_update, 0, sizeof(StageBrake), 5);
    if (b != 0) {
        Float s = stage.speed_to;

        b->to = to;
        b->accel = accel;
        b->at = b->to - s * s * (1.0f / (b->accel * 2.0f));
    }
    return b;
}

/* 8C083348: op 0x1A TO ACCEL: the scroll stops at TO * 0.0001, slowing by ACCEL * 0.0001 (a brake); waits a
   frame if the task cannot be made */
Sint32 script_op1a(StageTask *w)
{
    if (stage_brake_create((Float)w->pc[1] * 0.0001f, (Float)w->pc[2] * 0.0001f) != 0) return 3;
    return 0;
}

/* 8C08337C: runs the script until an op returns 0 (wait), stepping by the words each returns; then the path
   at the stage's position */
void script_run(StageTask *w)
{
    Sint32 n;

    while ((n = script_ops[*w->pc](w)) != 0)
        w->pc += n;
    path_eval(w->path, stage.pos, &stage.path_pos, stage.path_ang, &stage.path_extra);
}

/* 8C0833DC: a player joins with Start (and a credit); returns 1 if so */
Sint32 stage_join(Sint32 pl)
{
    if (U8(DAT_8c174e4c) & (1 << pl)) return 0;
    if (U8(stage.flags[2]) != 0) return 0;
    if (((U8(DAT_8c174e54) | U8(DAT_8c174e50)) & (1 << pl)) == 0 && (pad1_q[(Uint8)pl]->pressed & PAD_START) != 0 &&
        FUN_8c0801bc(pl) != 0) {
        FUN_8c0825dc(pl);
        FUN_8c080a74(pl);
        snd_midi_play(0, 11);
        if (U8(DAT_8c174e4c) == 3) stage.unk_18 = 1;
        return 1;
    }
    return 0;
}

/* 8C08348C */
void stage_join_both(void)
{
    stage_join(0);
    stage_join(1);
}

/* 8C0834A4: the continue count's voice */
void stage_continue_voice(void)
{
    Uint16 voices[10] = { 55, 54, 53, 52, 51, 50, 49, 48, 47, 46 };

    snd_midi_play(0, voices[U8(stage.continues)]);
}

/* 8C083500: the stage task's draw: in scene 11 Start leaves it; in a game, the continue screen's count and text,
   and the players joining */
void stage_task_draw(StageTask *w)
{
    char buf[12];
    Uint8 start;

    if (g_mode_prev == 11 && g_attract_q == 0) {
        Uint8 who = DAT_8c1e7d20;

        start = 0;
        if (who & 1) start |= pad1_q[0]->pressed & PAD_START;
        if (who & 2) start |= pad1_q[1]->pressed & PAD_START;
        if (start != 0) {
            fade_set(0xFF, 0, 0, 0);
            FUN_8c082644();
            g_mode = stage.next_mode;
        } else FUN_8c080370(2);
    } else if (g_attract_q == 0) {
        if (stage.flags[2] == 0 && stage.flags[1] != 0) {
            if (DAT_8c174d7c != 0) {
                stage.continues = 9;
                stage.continue_timer = 127;
            }
            if (stage.continue_timer == 0) {
                if (stage.continues != 0) {
                    stage.continues--;
                    stage.continue_timer = 127;
                }
            } else {
                if (stage.continue_timer == 120) stage_continue_voice();
                stage.continue_timer--;
            }
        }
        if (DAT_8c174e4c == 0 && stage.flags[3] == 0 && stage.flags[1] != 0 && DAT_8c1e7e88[0]->state == 4 &&
            DAT_8c1e7e88[1]->state == 4 && stage.flags[2] == 0) {
            SpritePos pos = { 320.0f, 240.0f, 1.0019f, 1.5f, 1.5f };

            sscanf(buf, "CONTINUE? %d", stage.continues);
            text_draw(0x502, buf, &pos, 0);
        }
        if (stage_join(0)) {
            if (DAT_8c174e38 == 0) pause_end = 1;
            DAT_8c174e34 &= ~1;
        }
        if (stage_join(1)) {
            if (DAT_8c174e38 == 0) pause_end = 1;
            DAT_8c174e34 &= ~2;
        }
    }
}

/* 8C083730: the stage task's update: the demo's end in the attract, the pause when both ships are out; the scroll
   (speed to speed_to by accel, not past the path's end), the script, and the script's camera numbers to the
   camera */
void stage_task_update(StageTask *w)
{
    stage.flags[6] = 0;
    if (g_mode_prev != 11) {
        if (g_attract_q != 0) {
            w->frames++;
            if (w->frames == 0xEE2) {
                DAT_8c175098 = 0;
                fade_set(0, 0, 0, 0);
                fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 90);
            } else if (w->frames == 0xF3C) {
                snd_stop_all();
                g_mode = 4;
                return;
            }
        } else if (DAT_8c174e4c == 0 && DAT_8c1e7e88[0]->state == 4 && DAT_8c1e7e88[1]->state == 4 &&
                   stage.flags[3] == 0) {
            g_paused_q = 2;
        }
    }
    if (stage.speed != stage.speed_to) {
        if (stage.speed > stage.speed_to) {
            stage.speed -= stage.accel;
            if (stage.speed_to > stage.speed) stage.speed = stage.speed_to;
        } else {
            stage.speed += stage.accel;
            if (stage.speed > stage.speed_to) stage.speed = stage.speed_to;
        }
    }
    stage.pos += stage.speed;
    if (stage.pos > w->path->length) stage.pos = w->path->length;
    script_run(w);
    DAT_8c1e7e90->unk_94 = stage.cam_unk_134;
    DAT_8c1e7e90->ang[0] = stage.path_ang[0] + stage.cam_ang_add[0];
    DAT_8c1e7e90->ang[1] = stage.path_ang[1] + stage.cam_ang_add[1];
    DAT_8c1e7e90->ang[2] = stage.path_ang[2] + stage.cam_ang_add[2];
    DAT_8c1e7e90->ang[3] = stage.path_extra + stage.cam_ang_add[3];
    DAT_8c1e7e90->pos[0] = stage.cam_pos_add[0];
    DAT_8c1e7e90->pos[1] = stage.cam_pos_add[1];
    DAT_8c1e7e90->pos[2] = stage.cam_pos_add[2];
    DAT_8c1e7e90->unk_90 = stage.cam_unk_138;
    DAT_8c1e7e90->unk_04 = stage.cam_unk_13c;
    DAT_8c1e7e90->dist = stage.cam_dist;
}

/* 8C083970: the stage task's end: its path freed */
void stage_task_end(StageTask *w)
{
    if (w->path != 0) path_free(w->path);
}

/* 8C083988: a stage's start (scenes 6-11): the stage task, which runs the script (its first ops here), the
   camera, the ships, the HUD */
void stage_begin_q(Sint32 *script)
{
    StageTask *w;
    Uint32 i;

    FUN_8c090740();
    FUN_8c08eea8(-1);
    FUN_8c08eeb4();
    chain_reset(0);
    chain_reset(1);
    if (g_mode_prev == 11) FUN_8c082624();
    stage.waits = 0;
    w = task_create((TaskFn)stage_task_update, (TaskFn)stage_task_draw, sizeof(StageTask), 0);
    ((Task *)w - 1)->end = (TaskFn)stage_task_end;
    ((Task *)w - 1)->level = 200;
    w->state = 0;
    for (i = 0; i < 20; i++) stage.flags[i] = 0;
    w->pc = script;
    w->path = 0;
    script_run(w);
    stage_cam_create_q(&stage.path_pos);
    DAT_8c1e7e90->on = 1;
    FUN_8c08abbc();
    stage.chain_max[1] = 0;
    stage.chain_max[0] = 0;
    DAT_8c1e7e88[1] = 0;
    DAT_8c1e7e88[0] = 0;
    player_create_q(0);
    player_create_q(1);
    FUN_8c088004();
    FUN_8c08705c(0);
    FUN_8c08705c(1);
    if (g_attract_q == 0) {
        FUN_8c08654c(0);
        FUN_8c08654c(1);
    } else if (g_mode_prev == 11) FUN_8c08654c(0);
    stage_hud_create_q();
    if (g_attract_q == 0 && g_mode_prev != 11) FUN_8c085b58();
    stage.unk_50 = 0;
    stage.unk_51 = 0;
    stage.unk_52 = 0;
    stage.unk_54 = 0;
    stage.unk_58 = 0;
    if (g_attract_q != 0) w->frames = 0;
    w->state = 1;
    FUN_8c08260c();
}

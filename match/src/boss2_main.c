/* boss2_main.c: the second boss's update (task boss2_update/8C0A2064, work 0x7A8, list 3): the opening move
   (boss2_open) and a state machine of 26 states: the two parts are hit and finish (and the ships are held at the
   end), the main motion is played with its steps, and each state's shots, pieces and sounds. */
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "game.h"
#include "sound.h"
#include "player.h"
#include "motion.h"
#include "bolt.h"
#include "wisp.h"
#include "aim.h"
#include "bullet.h"
#include "piece_fx.h"
#include "stage_bar.h"
#include "result.h"
#include "ship_emit.h"
#include "boss2_flare.h"
#include "boss_blast.h"
#include "boss2_main.h"

extern Player *ships_q[2];                  /* the ships' work, by player (player_update.h) */
extern Sint32 rand16(void);                                 /* 8C079530 */
extern Float rand_f(void);                                  /* 8C07954C */
extern void players_dec_26(void);                           /* 8C08260C */
extern void boss2_hit_a(void);
extern void boss2_hit_b(void);

typedef struct Pts6 { Float v[6]; } Pts6;
typedef struct Tbl5 { Sint16 v[5]; } Tbl5;
extern NJS_POINT3 DAT_8c0e8128[2];          /* the two parts' points, in the model's place */
extern Pts6 DAT_8c0e8140;                   /* two sets of 3 for 8C0A54E0 */
extern NJS_POINT3 DAT_8c0e8158[2];          /* the point the effect's start turns (one per frame parity) */
extern Tbl5 DAT_8c0e8170;              /* the frames between the shots, by how hurt it is */


/* 8C0A2E74: the opening move: 4 states by the byte at +0x186; returns 1 when the move is over */
Sint32 boss2_open(Boss2 *w)
{
    Float f;
    Float g;

    switch (w->open_state) {
    case 0:
        w->mend = 0;
        w->frame_a = motion_last(0x40000, 2);
        w->step_a = 2.0f;
        w->mflags = 1;
        w->motion = 2;
        w->frame_d = 90.0f;
        w->frame_e = 90.0f;
        w->step_c = 0.0f;
        w->open_t = 0;
        snd_midi_play(0, 0x105);
        w->open_state++;
        /* fall through */
    case 1:
        w->open_t += 0x40;
        if (w->open_t < 0x4000) {
            f = njSin(w->open_t);
            g = 1.0f - f;
            w->pos[0] = g * -72.5f;
            w->pos[1] = f * 17.5f + g * -30.0f;
            w->pos[2] = f * -30.0f + g * -30.0f;
            f = njCos(w->open_t << 1) * 0.5f + 0.5f;
            w->unk_134 = (Sint32)((1.0f - f) * 1024.0f + f * -6144.0f);
        } else {
            w->step_c = -1.0f;
            w->open_t = 0;
            w->open_t2 = 0;
            w->open_state++;
            snd_midi_play_wait(0, 4);
        }
        break;
    case 2:
        w->open_t += 0x800;
        if (w->open_t > 0x8000) {
            w->unk_134 = 0;
            w->open_t = 0;
            w->open_state++;
        }
        break;
    case 3:
        w->open_t += 0x100;
        if (w->open_t > 0x7fff) {
            w->pos[0] = 0.0f;
            w->pos[1] = 18.0f;
            w->pos[2] = -4.0f;
            w->unk_134 = 0;
            return 1;
        }
        f = (njCos(w->open_t) + 1.0f) * 0.5f;
        w->pos[0] = 0.0f;
        w->pos[1] = f * 17.5f + (1.0f - f) * 18.0f;
        w->pos[2] = f * -30.0f + (1.0f - f) * -4.0f;
        break;
    }
    if (w->open_state >= 2) {
        w->open_t2 += 0x100;
        if (w->open_t2 < 0x8000) {
            w->unk_134 = (Sint32)((njCos(w->open_t2) * 0.5f + 0.5f) * 1024.0f);
        }
    }
    return 0;
}


/* 8C0A3190: the second boss's update: the parts' hits, its sway, then its state (the opening, waits, the shots of
   each phase, the break-up and the end), its shots by how hurt it is, the motions and their sounds */
void boss2_update(void *work)
{
    Boss2 *w = work;
    Uint8 m;
    Uint8 side;
    Uint8 n;
    Uint8 i;
    Uint8 r;
    Sint32 ang;
    Sint32 a;
    Float f;
    Float g;
    Float sn;
    Float cs;
    Float speed;
    NJS_POINT3 pos;

    if (stage_state_q.flags[6] & 4) {
        if (w->hurt < 4) {
            w->hurt++;
        }
    }
    stage_bar_set(&w->ev_a);
    stage_bar_set(&w->ev_b);
    if (w->state >= 5 && w->state < 0x14) {
        Uint8 started = 0;

        if (w->done_a == 0 && w->ev_a.start == 0) {
            NJS_POINT3 p, v;

            w->hit_a = 1;
            w->done_a = 1;
            w->obj[0]->rec_a->hide = 0;
            w->obj[0]->hit_a = boss2_hit_a;
            njPushMatrixEx();
            njTranslate(0, w->pos[0], w->pos[1], 0.0f);
            njCalcPointEx(&DAT_8c0e8128[0], &p);
            njPopMatrixEx();
            v.x = 0.0f;
            v.y = -0.5f;
            v.z = 0.0f;
            bullet_burst_a(&p, &v);
            started = 1;
            ship_flash_burst((Uint8 *)w, 0);
            stage_state_q.flags[6] |= 2;
        }
        if (w->done_b == 0 && w->ev_b.start == 0) {
            NJS_POINT3 p, v;

            w->hit_b = 1;
            w->done_b = 1;
            w->obj[0]->rec_b->hide = 0;
            w->obj[0]->hit_b = boss2_hit_b;
            njPushMatrixEx();
            njTranslate(0, w->pos[0], w->pos[1], 0.0f);
            njCalcPointEx(&DAT_8c0e8128[1], &p);
            njPopMatrixEx();
            v.x = 0.0f;
            v.y = -0.5f;
            v.z = 0.0f;
            bullet_burst_a(&p, &v);
            started = 1;
            ship_flash_burst((Uint8 *)w, 1);
            stage_state_q.flags[6] |= 2;
        }
        if (started) {
            if ((w->done_a & w->done_b) == 0) {
                snd_shot_play((NJS_POINT3 *)w->pos, 0x116);
            } else {
                snd_shot_stop(w->port);
                w->state = 0x17;
                snd_midi_play(0, 0x104);
            }
        }
    }
    if (w->state > 3 && w->state < 0x17) {
        w->wave += 0x80;
        if (w->level != w->level_to) {
            if (w->level > w->level_to) {
                w->level = w->level - 0.01f;
                if (w->level < w->level_to) {
                    w->level = w->level_to;
                }
            } else {
                w->level = w->level + 0.01f;
                if (w->level > w->level_to) {
                    w->level = w->level_to;
                }
            }
        }
        w->pos[0] = w->level * njSin(w->wave);
    }
    ship_trail_calc((Uint8 *)w);
    switch (w->state) {
    case 0:
        w->open_state = 0;
        w->state++;
        /* fall through */
    case 1:
        if (boss2_open(w)) {
            w->state++;
        }
        break;
    case 2: {
        Pts6 pts = DAT_8c0e8140;

        boss2_flare_create(0, (NJS_POINT3 *)&pts.v[0]);
        boss2_flare_create(1, (NJS_POINT3 *)&pts.v[3]);
        boss_timer_create(w, &w->timer_on, &w->timer_end, 100);
        w->timer = 0;
        w->state++;
    }
        /* fall through */
    case 3:
        w->timer++;
        if (w->timer > 0x3c) {
            w->timer_on = 1;
            w->next = 6;
            w->limit = 0x200;
            w->state = 4;
        }
        break;
    case 4:
        w->level_to = 2.5f;
        w->timer = 0;
        w->state++;
        /* fall through */
    case 5: {
        Uint16 t = w->timer++;

        if (t > w->limit) {
            w->state = w->next;
        }
        break;
    }
    case 6:
        w->level_to = 1.0f;
        w->mend = 0;
        w->frame_a = 0.0f;
        w->step_a = 1.0f;
        w->mflags = 0;
        w->motion = 1;
        w->step_b = 1.0f;
        w->timer = 0;
        w->state++;
        /* fall through */
    case 7:
        if (w->mend) {
            w->state++;
        }
        break;
    case 8:
        w->mend = 0;
        w->frame_a = 0.0f;
        w->step_a = 2.0f;
        w->mflags = 1;
        w->motion = 0;
        w->timer = 0;
        w->state++;
        /* fall through */
    case 9:
        if ((w->timer & 0x7f) == 0) {
            if ((w->timer & 0x80) == 0) {
                w->ang_a = -0xA00;
                w->ang_b = 0xA00;
            } else {
                w->ang_a = -0xC40;
                w->ang_b = 0xC40;
            }
        }
        if ((w->timer & 0x40) == 0) {
            if ((w->timer & 0x3f) == 0) {
                w->port = snd_shot_play((NJS_POINT3 *)w->side[0].gun, 0x105);
                w->sound = 0x105;
            }
            if ((w->timer & 3) == 0) {
                speed = (Float)(w->timer & 0x3f) * 0.01f + 0.225f;
                pos.z = w->side[0].gun[2];
                ang = w->ang_a;
                for (i = 0; i < 4; i++) {
                    sn = njSin(ang);
                    cs = njCos(ang);
                    pos.x = cs * 3.5f + w->side[0].gun[0];
                    pos.y = sn * 3.5f + w->side[0].gun[1];
                    bolt_aim_b(speed, (w->ev_a.side & 1) ? 0x11 : 0x22, &pos, ang);
                    ang += 0x4000;
                }
                w->ang_a += 0x480;
            }
        } else {
            if ((w->timer & 0x3f) == 0) {
                w->port = snd_shot_play((NJS_POINT3 *)w->side[1].gun, 0x105);
                w->sound = 0x105;
            }
            if ((w->timer & 3) == 0) {
                speed = (Float)(w->timer & 0x3f) * 0.01f + 0.225f;
                pos.z = w->side[1].gun[2];
                ang = w->ang_b;
                for (i = 0; i < 4; i++) {
                    sn = njSin(ang);
                    cs = njCos(ang);
                    pos.x = w->side[1].gun[0] - cs * 3.5f;
                    pos.y = w->side[1].gun[1] - sn * 3.5f;
                    bolt_aim_b(speed, (w->ev_b.side & 1) ? 0x11 : 0x22, &pos, ang);
                    ang += 0x4000;
                }
                w->ang_b -= 0x480;
            }
        }
        w->timer++;
        if (w->timer > 0xff) {
            w->next = 10;
            w->limit = 0x80;
            w->state = 4;
        }
        break;
    case 10:
        w->debris_n[1] = 0;
        w->debris_n[0] = 0;
        w->timer = 0;
        w->state++;
        /* fall through */
    case 11:
        side = (w->timer >> 7) & 1;
        if ((w->timer & 0x7f) == 0) {
            w->port = snd_shot_play((NJS_POINT3 *)w->side[side].snd, 0x106);
            w->sound = 0x106;
        }
        ship_debris_emit(0.45f, (Uint8 *)w, side);
        w->timer++;
        if (w->timer > 0x1ff) {
            w->next = 0xc;
            w->limit = 0x40;
            w->state = 4;
        }
        break;
    case 12:
        w->mend = 0;
        w->frame_a = motion_last(0x40000, 1);
        w->step_a = -2.0f;
        w->mflags = 0;
        w->motion = 1;
        w->step_b = -1.0f;
        w->timer = 0;
        w->state++;
        /* fall through */
    case 13:
        if (w->mend) {
            w->next = 0xe;
            w->limit = 0x100;
            w->state = 4;
            w->state++;
        }
        break;
    case 14:
        w->level_to = 0.0f;
        w->mend = 0;
        w->frame_a = 0.0f;
        w->step_a = 2.0f;
        w->mflags = 1;
        w->motion = 2;
        w->mend_cd = 0;
        w->step_c = 1.0f;
        w->swing = 0;
        w->timer = 0;
        w->state++;
        /* fall through */
    case 15:
        w->swing += 0x80;
        if (w->swing < 0x8000) {
            f = (njCos(w->swing) + 1.0f) * 0.5f;
            w->pos[1] = f * 18.0f + (1.0f - f) * 7.25f;
            w->pos[2] = f * -4.0f;
        } else {
            w->pos[1] = 7.25f;
            w->pos[2] = 0.0f;
            w->state = 0x10;
        }
        break;
    case 16:
        w->timer = 0;
        w->state++;
        /* fall through */
    case 17:
        if ((w->timer & 0x3f) == 0) {
            n = w->timer >> 6;
            if (n < 4) {
                r = rand16() & 3;
                while (r < 0x10) {
                    ship_seq_create((Uint8 *)w, n & 1, r);
                    r += 4;
                }
            } else if (n == 6) {
                r = rand16() & 3;
                while (r < 0x10) {
                    ship_seq_create((Uint8 *)w, 0, r);
                    r += 4;
                }
                r = rand16() & 3;
                while (r < 0x10) {
                    ship_seq_create((Uint8 *)w, 1, r);
                    r += 4;
                }
            }
        }
        w->timer++;
        if (w->timer > 0x200) {
            w->state = 0x12;
        }
        break;
    case 18:
        w->level_to = 2.5f;
        w->mend_cd = 0;
        w->step_c = -1.0f;
        w->swing = 0;
        w->state++;
        /* fall through */
    case 19:
        w->swing += 0x80;
        if (w->swing < 0x8000) {
            f = (njCos(w->swing) + 1.0f) * 0.5f;
            g = 1.0f - f;
            w->pos[1] = f * 7.25f + g * 18.0f;
            w->pos[2] = g * -4.0f;
        } else {
            w->pos[1] = 18.0f;
            w->pos[2] = -4.0f;
            w->round++;
            if (w->round == 2) {
                w->next = 0x14;
            } else {
                w->next = 6;
            }
            w->limit = 0x100;
            w->state = 4;
        }
        break;
    case 20:
        if (w->timer_end) {
            w->state = 0x15;
        }
        break;
    case 21:
        ((Uint8 *)ships_q[0])[1] |= 0x40;
        ((Uint8 *)ships_q[1])[1] |= 0x40;
        w->closing = 1;
        w->state++;
        /* fall through */
    case 22:
        if (w->drift < 0.5f) {
            w->drift += 0.0025f;
        }
        w->pos[1] += w->drift;
        if (w->pos[1] > 120.0f) {
            w->state = 0x19;
        }
        break;
    case 23:
        ((Uint8 *)ships_q[0])[1] |= 0x40;
        ((Uint8 *)ships_q[1])[1] |= 0x40;
        bonus_keep_set(1);
        w->step_a = 0.0f;
        w->step_b = 0.0f;
        w->step_c = 0.0f;
        w->timer_end = 1;
        w->timer = 0;
        w->state++;
        /* fall through */
    case 24: {
        NJS_POINT3 vel, p;

        if (w->timer == 0x1e && w->part_c == 0) {
            w->part_c = 1;
        }
        if (w->timer == 0x5a && w->part_f == 0) {
            w->part_f = 1;
        }
        if (w->timer == 0x96 && w->part_e == 0) {
            w->part_e = 1;
        }
        if (w->timer == 0xd2 && w->part_d == 0) {
            w->part_d = 1;
        }
        vel.x = rand_f() * 0.25f;
        vel.y = rand_f() * 0.125f + -2.0f;
        vel.z = 0.0f;
        side = w->timer & 1;
        njPushMatrixEx();
        njSetMatrix(0, &w->matrix);
        hud_point_turn(&DAT_8c0e8158[side], &p);
        njPopMatrixEx();
        ang = 0x22;
        if ((w->timer & 4) == 0) {
            ang = 0xa2;
        }
        a = rand16();
        bullet_create(ang, &p, &vel, a, (rand16() & 0x1ff) + 0xFFFFFF00, 0.0f, 0.95f, 1.0f);
        if (w->timer == 0xb4) {
            boss_blast_create(w, &w->matrix, 1.0f);
        }
        w->pos[2] = w->pos[2] - 0.15f;
        w->unk_134 += 0x10;
        w->unk_12c += -8;
        w->timer++;
        break;
    }
    case 25:
        players_dec_26();
        task_end(w);
        return;
    }
    if (w->state >= 5 && w->state < 0x14) {
        Tbl5 tbl = DAT_8c0e8170;
        NJS_POINT3 *gun;
        Uint32 kind;
        Uint8 pflags;

        w->shot_wait++;
        if (w->shot_wait == tbl.v[w->hurt]) {
            if ((w->shots & 1) == 0) {
                gun = (NJS_POINT3 *)&w->side[1];
                kind = (w->ev_b.side & 1) ? 0x11 : 0x22;
                pflags = 4;
            } else {
                gun = (NJS_POINT3 *)&w->side[0];
                kind = (w->ev_a.side & 1) ? 0x11 : 0x22;
                pflags = 7;
            }
            if ((w->shots & 2) == 0) {
                f = rand_f();
                ang = (Sint32)(f * 7168.0f) + aim_angle(2, (Float *)gun);
            } else {
                ang = aim_angle(2, (Float *)gun);
            }
            wisp_aim_a(0.25f, kind, gun, ang);
            piece_spawn(pflags, w, gun, 0.5f, 10.0f);
            w->shots++;
            w->shot_wait = 0;
        }
    }
    m = motion_step(w->mflags, 0x40000, w->motion, &w->frame_a, w->step_a);
    w->mend = m;
    m = 0;
    if (w->part_c == 0) {
        m = motion_step(0, 0x40004, 0, &w->frame_b, w->step_b);
    } else {
        ship_part_a_update((Uint8 *)w, 0);
    }
    if (w->part_d == 0) {
        m |= motion_step(0, 0x40005, 0, &w->frame_c, w->step_b);
    } else {
        ship_part_a_update((Uint8 *)w, 1);
    }
    w->mend_ab = m;
    if (w->step_b > 0.0f) {
        if (w->frame_b == 1.0f) {
            snd_shot_play(0, 0x101);
        } else if (w->frame_b == 32.0f) {
            snd_shot_play(0, 0x102);
        } else if (w->frame_b == 90.0f) {
            snd_shot_play(0, 0x103);
        } else if (w->frame_b == 115.0f) {
            snd_shot_play(0, 0x104);
        }
    } else if (w->step_b < 0.0f) {
        if (w->frame_b == 119.0f) {
            snd_shot_play(0, 0x107);
        } else if (w->frame_b == 70.0f) {
            snd_shot_play(0, 0x108);
        } else if (w->frame_b == 65.0f) {
            snd_shot_play(0, 0x109);
        } else if (w->frame_b == 5.0f) {
            snd_shot_play(0, 0x10a);
        }
    }
    m = 0;
    if (w->part_e == 0) {
        m = motion_step(0, 0x40006, 0, &w->frame_d, w->step_c);
    } else {
        ship_part_b_update((Uint8 *)w, 0);
    }
    if (w->part_f == 0) {
        m |= motion_step(0, 0x40007, 0, &w->frame_e, w->step_c);
    } else {
        ship_part_b_update((Uint8 *)w, 1);
    }
    if (w->port != -1) {
        w->port = snd_shot_playing(w->port, w->sound);
    }
    if (w->step_c > 0.0f) {
        if (w->frame_d == 1.0f) {
            snd_shot_play(0, 0x10b);
        } else if (w->frame_d == 80.0f) {
            snd_shot_play(0, 0x102);
        } else if (w->frame_d == 92.0f) {
            snd_shot_play(0, 0x10d);
        } else if (w->frame_d == 100.0f) {
            snd_shot_play(0, 0x10e);
        }
    } else if (w->step_c < 0.0f) {
        if (w->frame_d == 115.0f) {
            snd_shot_play(0, 0x10f);
        } else if (w->frame_d == 100.0f) {
            snd_shot_play(0, 0x110);
        } else if (w->frame_d == 88.0f) {
            snd_shot_play(0, 0x111);
        } else if (w->frame_d == 10.0f) {
            snd_shot_play(0, 0x112);
        } else if (w->frame_d == 1.0f) {
            snd_shot_play(0, 0x109);
        }
    }
    w->mend_cd = m;
}

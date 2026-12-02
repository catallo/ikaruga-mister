/* stage4_part.c: stage 4's part, its update (8C0B8554, task work 0x380, set up and drawn by stage4_set.c): a state
   machine of 21 states. It comes in turning (0 to 5), starts its pieces (guns, pods: stage4_part_init), opens (6 to 7),
   makes its arms (8), plays its motion (9 to 12), moves out and back with the stage (13 to 14), turns with the
   rate stepped by its counters (15 to 19) and ends in blasts (19). Every state's end then lowers its turn by 16 while
   the state is under 4 and runs its motion. */
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "sound.h"
#include "motion.h"
#include "bullet.h"
#include "result.h"

#include "boss_core.h"
#include "boss_blast.h"
#include "stage4_arm.h"
#include "stage4_set.h"
#include "stage4_part.h"

extern Uint8 DAT_8c174e18;                  /* 8C174E18: the stage's setting (0, 1 or other) */
extern Sint32 DAT_8c200e14;                 /* 8C200E14: the spin's step (stage4_spin.c) */
extern Sint32 rand16(void);                 /* 8C079530 */
extern void players_dec_26(void);           /* 8C08260C */
extern Float rand_f(void);                  /* 8C07954C */
extern Sint32 __l_mods(Sint32 a, Sint32 b); /* 8C078228: a signed remainder */

/* 8C0B8554: the part's update */
void stage4_part_update(Stage4Part *part)
{
    Stage4PartWork *p = (Stage4PartWork *)part;
    Sint32 a;
    Float t;
    Float u;
    Uint8 c;
    Uint16 n;
    NJS_POINT3 pos;
    NJS_POINT3 vel;
    Sint32 spin;
    Sint32 angle;
    Float size;

    switch (p->state) {
    case 0:
        p->phase = 0;
        p->timer_start = 0;
        p->timer_end = 0;
        p->state++;
        break;
    case 2:
        p->phase += 12;
        a = p->phase;
        if (a < 0x2000) {
            a = a << 1;
        } else if (a < 0x6000) {
            a = 0x4000;
        } else if (a < 0xA000) {
            a = ((a - 0x6000) << 1) + 0x4000;
        } else if (a < 0xE000) {
            a = 0xC000;
        } else {
            a = ((a - 0xE000) << 1) + 0xC000;
        }
        p->pos.x = njSin(a) * 17.25f;
        p->pos.z = njCos(p->phase) * 22.5f;
        break;
    case 3:
        if (p->pos.z > 22.5f) {
            p->pos.z -= 0.025f;
        }
        break;
    case 4:
        players_dec_26();
        p->started = 0;
        p->phase = 0;
        p->save[0] = p->pos.x;
        p->save[1] = p->pos.y;
        p->save[2] = p->pos.z;
        p->save[3] = (Float)p->tilt_x;
        p->save[4] = (Float)(Uint16)(p->turn - 0x10);
        p->save[5] = (Float)p->tilt_z;
        p->state++;
        break;
    case 5:
        if (p->started == 0 && p->phase > 0x5400) {
            stage4_part_init(part);
            p->started = 1;
        }
        if (p->phase < 0x8000) {
            p->phase += 26;
            if (p->phase > 0x8000) {
                p->phase = 0x8000;
            }
            t = njCos(p->phase) * 0.5f + 0.5f;
            p->pos.x = p->save[0] * t;
            u = 1.0f - t;
            p->pos.y = p->save[1] * t + u * -12.5f;
            p->pos.z = p->save[2] * t + u * -27.5f;
            u = u * 65536.0f;
            DAT_8c200e14 = (Sint32)u;
            p->save[4] -= 16.0f;
            p->turn = (Sint32)(p->save[4] * t + u);
        }
        if (stage_state_q.pos > 4511.61621f) {
            p->state++;
        }
        break;
    case 6:
        p->arms_made = 0;
        p->pos.x = 0.0f;
        p->pos.y = -12.5f;
        p->pos.z = -27.5f;
        p->turn = 0;
        p->area_on = 1;
        p->area_hit = 0;
        stage4_area_make(part);
        snd_shot_play(0, 0x102);
        p->unk_18 = 0.0f;
        p->phase = 0;
        p->state++;
        /* fall through */
    case 7:
        if (p->phase < 0x8000) {
            p->phase += 0x100;
            t = -njCos(p->phase) * 0.5f + 0.5f;
            p->open_a = t * 4.0f;
            p->open_b = t * -21.5f;
        } else {
            p->phase = 0;
            p->open_a = 4.0f;
            p->open_b = -21.5f;
            p->area_hit = 1;
            p->count = 0;
            if (DAT_8c174e18 == 0) {
                p->shot_kind = 4;
            } else if (DAT_8c174e18 == 1) {
                p->shot_kind = 2;
            } else if (DAT_8c174e18 == 2) {
                p->shot_kind = 0;
            }
            boss_count_make((BossCore *)p);
            snd_shot_play(0, 0x103);
            p->state++;
        }
        break;
    case 8:
        c = p->arms_made;
        if (c < 0x36) {
            n = p->count;
            if ((n & 0x1F) == 0) {
                if (c < 0x12) {
                    stage4_arm_make(part, __l_mods(c, 6) > 2, n & 0x20);
                } else if (c < 0x1E) {
                    stage4_arm_make(part, __l_mods(c, 2) > 0, n & 0x20);
                } else {
                    stage4_arm_make(part, __l_mods(c, 4) > 1, n & 0x20);
                }
                p->arms_made++;
            }
            p->phase += 0x38;
            p->open_a = (njCos(p->phase) - 1.0f) * -5.0f + 4.0f;
            p->count++;
        } else {
            p->area_hit = 0;
            p->open_old = p->open_a;
            p->phase = 0;
            p->count = 0;
            p->state++;
        }
        break;
    case 9:
        n = p->count;
        p->count = n + 1;
        if (n > 0x1F) {
            p->phase += 0x100;
            if (p->phase == 0x8000) {
                snd_midi_play(0, 0x10B);
                p->mflags = 0;
                p->motion = 1;
                p->mode = 1;
                p->frame = 0.0f;
                p->timer_start = 0;
                p->timer_end = 0;
                boss_timer_create(p, &p->timer_start, &p->timer_end, 30);
            } else if (p->phase < 0x10000) {
                if (p->phase < 0x8000) {
                    p->open_b = (njCos(p->phase) * 0.5f + 0.5f) * -21.5f;
                }
                p->open_a = p->open_old * (njCos(p->phase >> 1) * 0.5f + 0.5f);
            } else {
                p->open_a = 0.0f;
                p->open_b = 0.0f;
                p->count = 0;
                p->state++;
            }
        }
        break;
    case 10:
        if (p->motion == 1 && p->drawn != 0) {
            p->mflags = 1;
            p->motion = 2;
            p->frame = 0.0f;
            p->flag_31 = 1;
            p->timer_start = 1;
            p->state++;
        }
        break;
    case 11:
        if (p->step_41 == 2) {
            p->port = snd_shot_play(0, 0x104);
            p->step_41++;
        }
        if (p->timer_end == 0) {
            if (p->pods_left == 0 && p->guns_left == 0) {
                p->timer_end = 1;
                snd_shot_stop(p->port);
                p->port = -1;
                p->count = 0;
                p->state++;
            }
        } else {
            p->flag_31 = 0;
            p->mflags = 2;
            p->motion = 1;
            p->frame = motion_last(0x20001, 1);
            p->mode = 2;
            snd_shot_stop(p->port);
            p->port = -1;
            p->count = 0;
            p->state++;
        }
        break;
    case 12:
        n = p->count;
        p->count = n + 1;
        if (n > 0x3C) {
            p->state++;
        }
        break;
    case 13:
        players_dec_26();
        p->flag_27 = 1;
        p->phase = 0;
        p->save[0] = p->pos.x;
        p->save[1] = p->pos.y;
        p->save[2] = p->pos.z;
        p->save[3] = (Float)p->tilt_x;
        p->save[4] = (Float)p->turn;
        p->save[5] = (Float)p->tilt_z;
        p->state++;
        break;
    case 14:
        if (stage_state_q.pos > 4571.61621f) {
            p->area_on = 0;
        }
        if (p->motion != 3 && stage_state_q.pos > 5186.69873f) {
            p->mflags = 0;
            p->motion = 3;
            p->frame = 0.0f;
        }
        if (p->phase < 0x8000) {
            p->phase += 20;
            if (p->phase > 0x8000) {
                p->phase = 0x8000;
            }
            t = njCos(p->phase) * 0.5f + 0.5f;
            p->pos.x = p->save[0] * t;
            u = 1.0f - t;
            p->pos.y = p->save[1] * t;
            p->pos.z = u * -9.5f + p->save[2] * t;
            p->turn = DAT_8c200e14 = (Sint32)(u * -65536.0f);
        }
        if (stage_state_q.pos > 5410.69873f) {
            p->state++;
        }
        break;
    case 15:
        p->timer_start = 0;
        p->timer_end = 0;
        boss_timer_create(p, &p->timer_start, &p->timer_end, 100);
        p->flag_30 = 1;
        p->flag_26 = 0;
        p->pos.x = 0.0f;
        p->pos.y = 0.0f;
        p->pos.z = -9.5f;
        p->turn = 0;
        p->rate = 0;
        p->limit = 0x20;
        p->count = 0;
        p->slow = 0;
        p->mask = 7;
        p->state++;
        snd_midi_play_wait(0, 2);
        break;
    case 16:
        if (p->timer_end != 0) {
            p->state = 0x12;
        } else {
            if ((p->count & p->mask) == 0) {
                if (p->limit > 0) {
                    if (p->limit > p->rate) {
                        p->rate++;
                    }
                } else if (p->rate > p->limit) {
                    p->rate--;
                }
            }
            p->turn += p->rate;
            p->count++;
        }
        break;
    case 17:
        bonus_keep_set(1);
        p->timer_end = 1;
        p->slow = 1;
        p->rate = 0;
        p->state++;
        /* fall through */
    case 18:
        players_dec_26();
        p->count = 0;
        p->flag_26 = 1;
        p->state++;
        /* fall through */
    case 19:
        if ((p->count & p->mask) == 0) {
            if (p->rate > 0) {
                p->rate--;
            } else if (p->rate < 0) {
                p->rate++;
            }
        }
        p->turn += p->rate;
        if (p->slow == 0) {
            if (p->count == 0x3D4) {
                players_dec_26();
                p->state++;
            }
        } else {
            n = p->count;
            if (n > 0x1E && (n & 1) == 0) {
                if ((n & 2) == 0) {
                    pos.x = rand_f() * 80.0f + p->pos.x;
                    pos.z = rand_f() * 80.0f + p->pos.z;
                    pos.y = p->pos.y - (rand_f() * 5.0f + 60.0f);
                } else {
                    pos.x = rand_f() * 100.0f + p->pos.x;
                    pos.z = rand_f() * 100.0f + p->pos.z;
                    pos.y = rand_f() * 25.0f + p->pos.y;
                }
                vel.z = 0.0f;
                vel.y = 0.0f;
                vel.x = 0.0f;
                size = rand_f();
                angle = rand16();
                spin = (rand16() & 0x1FF) - 256;
                bullet_create(0xB2, &pos, &vel, angle, spin, 0.0f, 0.95f, size * 0.25f + 0.75f);
            }
            if (p->count == 0x320) {
                boss_blast_create(p, &p->mat_74, 5.0f);
                p->flag_27 = 0;
            }
            if (p->count == 0x3D4) {
                task_end(p);
                return;
            }
        }
        p->count++;
        break;
    case 20:
        return;
    }
    if (p->state < 4) {
        p->turn -= 0x10;
    }
    p->reach_a = 5.0f;
    p->reach_b = 49.0f;
    p->drawn = motion_step(p->mflags, 0x20001, p->motion, &p->frame, 0.25f);
}

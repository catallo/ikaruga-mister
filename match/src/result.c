/* result.c: the stage's result screen: the boss-destroy bonus (a count of seconds in 10000 points) and the boss's
   time counter that makes it; the "banners" (lines of text that appear one by one); the result screen's state
   machine (a task that shows the bonus, the stage's score, its chain and the play rank, then fades out); the
   clear bonus of the last stage; and the rank of a score. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "screen.h"
#include "sound.h"
#include "sprite.h"
#include "text.h"
#include "player.h"
#include "result.h"

/* The C library's sprintf is at 8C074D0C, which names_sdk.tsv calls sscanf (it calls _fmtout to a string) */
#define sprintf sscanf

extern Uint8 stage_state_q[];               /* the stage's state (script.h's StageState), as bytes here */
#define SS8(o) (*(Uint8 *)(stage_state_q + (o)))
#define SS16(o) (*(Uint16 *)(stage_state_q + (o)))
#define SS32(o) (*(Uint32 *)(stage_state_q + (o)))
extern Player *ships_q[2];                  /* the ships' work, by player (player_update.h) */
extern Sint32 DAT_8c175098;                 /* the screen's colour effect: 0 here */
extern void score_add(Uint8 pl, Sint32 n);                  /* 8C082514 */
extern void score_record_stage(Uint32 pl);                  /* 8C085250 */
extern Sint32 score_units_add(Sint32 a, Sint32 b);          /* 8C085208 */
extern void players_dec_26(void);                           /* 8C08260C */

/* the play ranks, from S++ to C, and DOT EATER! (nothing fired) and DOT EATERS! (both) */
char *rank_names[14] = {
    "S++", "S+", "S", "A++", "A+", "A", "B++", "B+", "B", "C++", "C+", "C", "DOT EATER!", "DOT EATERS!",
};

/* 8C08EEA8: the boss bonus is kept (1) or made 0 when a result screen opens (0) */
void bonus_keep_set(Uint8 keep)
{
    DAT_8c200dec = keep;
}

/* 8C08EEB4: the boss-destroy bonus to 0 */
void bonus_reset(void)
{
    DAT_8c1ffddc = 0;
}

/* 8C08EEC0: the boss-destroy bonus up by n */
void bonus_add(Sint16 n)
{
    DAT_8c1ffddc = DAT_8c1ffddc + n;
}

/* 8C08EED0: a banner's draw: its text at its place, in the alpha of the result it belongs to */
void banner_draw(void *work)
{
    Banner *b = work;

    ((Uint8 *)&draw_color_a)[3] = b->owner->alpha;
    text_draw(0x20000500, b->text, &b->pos, 0);
}

/* 8C08EEF8: a banner's update: it ends with its result, or when that result's alpha is 0 */
void banner_update(void *work)
{
    Banner *b = work;

    if (((Task *)b->owner)[-1].dying == 0) {
        if (b->owner->alpha == 0) {
            task_end(b);
        }
    } else {
        task_end(b);
    }
}

/* 8C08EF2C: makes a banner (task banner_update/banner_draw, work 0x20, list 4): a text at (x, y) as the player
   sees it, at a scale, for a result */
void banner_create(Float x, Float y, Float scale, Result *owner, char *text)
{
    Banner *b;

    b = task_create(banner_update, banner_draw, 0x20, 4);
    if (b != 0) {
        b->owner = owner;
        side_pos(1, (NJS_POINT2 *)&b->pos, x, y);
        b->pos.z = 1.0019f;
        b->pos.sy = scale;
        b->pos.sx = scale;
        b->text = text;
    }
}

/* 8C08EFA4: the result's play rank for a score: DOT EATER (13 for both ships, 12 for one) when the ships that are
   in never fired, counted by the stage's state (+0x5C, +0x5D); else how many of the stage's limits it is below */
void result_rank_pick(Result *w, Uint32 score)
{
    Uint32 *limits;
    Uint8 rank;
    Sint32 i;

    if (DAT_8c174e4c == 3) {
        if (ships_q[0]->fired2 == 0 && ships_q[1]->fired2 == 0) {
            SS8(0x5C)++;
            SS8(0x5D)++;
            w->rank = 13;
            return;
        }
    } else {
        if ((DAT_8c174e4c & 1) != 0 && ships_q[0]->fired2 == 0) {
            SS8(0x5C)++;
            w->rank = 12;
            return;
        }
        if ((DAT_8c174e4c & 2) != 0 && ships_q[1]->fired2 == 0) {
            SS8(0x5D)++;
            w->rank = 12;
            return;
        }
    }
    limits = w->ranks;
    rank = 0;
    for (i = 0; score < limits[i]; i++) {
        rank++;
    }
    w->rank = rank;
}

/* 8C08F064: the result's draw: while its state is below 15, two sprites (0x11B00, 0x11B01) in its alpha */
void result_draw(void *work)
{
    Result *w = work;

    if (w->state < 15) {
        ((Uint8 *)&draw_color_a)[3] = w->alpha;
        sprite_draw_pos(0x2500000C, 0x11B00, (SpritePos *)&w->pos, 0);
        sprite_draw_pos(0x2500000C, 0x11B01, (SpritePos *)&w->pos, 0);
    }
}

/* 8C08F0C8: a frame of the result screen: by its state it makes the banners (the boss bonus, the score, the chain,
   the rank) a line at a time, pausing between; at the end it fades out and returns 1. The rest of the frame: the
   alpha up while it is shown, the screen darkening to its target */
Sint32 result_step(Result *w)
{
    Uint32 m8;
    Uint32 a, c, e;
    Uint16 chain1, chain2;

    switch (U8(w->state)) {
    case 0:
        DAT_8c175098 = 0;
        w->fading = 1;
        if (g_mode_prev != 10) {
            w->target = 255;
            w->level = 0;
            snd_midi_vol(0, -127, 0x4000);
            snd_midi_vol(7, -127, 0x4000);
        } else {
            w->target = 100;
            w->level = 0;
        }
        w->timer = 0;
        w->state++;
        break;
    case 1:
        if (++w->timer > 90) {
            w->timer = 0;
            w->state++;
        }
        break;
    case 2:
        banner_create(0.0f, -64.0f, 1.0f, w, "BOSS DESTROY BONUS");
        w->timer = 0;
        snd_midi_play(0, 27);
        w->state++;
        break;
    case 3:
    case 7:
    case 9:
    case 11:
    case 16:
        if (++w->timer > 45) {
            w->timer = 0;
            w->state++;
        }
        break;
    case 4:
        banner_create(0.0f, -32.0f, 1.0f, w, w->bonus_text);
        if ((w->players & 1) != 0) {
            score_add(0, DAT_8c1ffddc * 10000);
        }
        if ((w->players & 2) != 0) {
            score_add(1, DAT_8c1ffddc * 10000);
        }
        snd_midi_play(0, 25);
        w->timer = 0;
        w->state++;
        break;
    case 5:
        if (++w->timer > 45) {
            score_record_stage(0);
            score_record_stage(1);
            m8 = g_mode_prev * 8;
            chain1 = SS16(0x56 + m8);
            a = SS32(0x50 + m8);
            c = SS32(0x80 + m8);
            chain2 = SS16(0x86 + m8);
            if (SS8(0x18) != 0) {
                e = score_units_add(a, c);
            } else if (w->players == 1) {
                e = a;
            } else {
                e = c;
            }
            sprintf(w->score_text, "%d", e);
            if (SS8(0x18) != 0) {
                sprintf(w->chain_text, "(MAX %d/%d CHAIN)", chain1, chain2);
            } else if (w->players == 1) {
                sprintf(w->chain_text, "(MAX %d CHAIN)", chain1);
            } else {
                sprintf(w->chain_text, "(MAX %d CHAIN)", chain2);
            }
            result_rank_pick(w, e);
            w->timer = 0;
            w->state++;
        }
        break;
    case 6:
        banner_create(0.0f, 16.0f, 1.0f, w, "YOUR SCORE(THIS STAGE)");
        w->timer = 0;
        snd_midi_play(0, 27);
        w->state++;
        break;
    case 8:
        banner_create(0.0f, 48.0f, 1.0f, w, w->score_text);
        banner_create(0.0f, 64.0f, 1.0f, w, w->chain_text);
        snd_midi_play(0, 25);
        w->timer = 0;
        w->state++;
        break;
    case 10:
        banner_create(0.0f, 128.0f, 1.0f, w, "YOUR PLAY RANK");
        w->timer = 0;
        snd_midi_play(0, 27);
        w->state++;
        break;
    case 12:
        banner_create(0.0f, 160.0f, 1.0f, w, rank_names[w->rank]);
        snd_midi_play(0, 25);
        w->timer = 0;
        w->state++;
        break;
    case 13:
        w->timer = 0;
        w->fading = 0;
        w->state++;
        break;
    case 14:
        if (w->timer++ > 150) {
            if (g_mode_prev == 10) {
                if (w->level > 3) {
                    w->level -= 3;
                } else {
                    w->level = 0;
                }
                fade_set(w->level, 0, 0, 0);
            }
            if (w->alpha != 0) {
                w->alpha -= 5;
            } else {
                if (g_mode_prev != 10) {
                    snd_stop_all();
                }
                return 1;
            }
        }
        break;
    }
    if (w->state < 13 && w->alpha < 255) {
        w->alpha += 5;
    }
    if (w->fading != 0 && w->target > w->level) {
        w->level++;
        fade_set(w->level, 0, 0, 0);
    }
    return 0;
}

/* 8C08F594: the result's update: a frame of result_step, five when a player holds B1 or B2; at its end the stage
   is told (players_dec_26) and the task ends (in the practice, 8C174E50 to 0) */
void result_update(void *work)
{
    Result *w = work;
    Sint32 n, i;

    n = 1;
    if ((DAT_8c174e4c & 1) != 0 && (pad1_q[0]->on & 6) != 0) {
        n = 5;
    }
    if ((DAT_8c174e4c & 2) != 0 && (pad1_q[1]->on & 6) != 0) {
        n = 5;
    }
    for (i = 0; i < n; i++) {
        if (result_step(w) != 0) {
            players_dec_26();
            task_end(w);
            if (g_mode_prev == 10) {
                DAT_8c174e50 = 0;
            }
            return;
        }
    }
}

/* 8C08F630: the result screen (task result_update/result_draw, work 0x4C, list 0) for a stage whose rank limits are
   given, unless the stage does not allow it (8C1E7D4D); the ships and the players' controls are held while it shows
   (not in the practice) */
void result_create(Uint32 *ranks)
{
    Result *w;

    if (SS8(0x29) == 0) {
        w = task_create(result_update, result_draw, 0x4C, 0);
        if (w != 0) {
            w->players = DAT_8c174e4c;
            w->ranks = ranks;
            w->timer = 0;
            w->state = 0;
            if (DAT_8c200dec == 0) {
                DAT_8c1ffddc = 0;
            }
            sprintf(w->bonus_text, "%d", DAT_8c1ffddc * 10000);
            w->pos.x = 288.0f;
            w->pos.y = 96.0f;
            w->pos.z = 1.0019f;
            w->alpha = 0;
            w->fading = 0;
        }
        SS8(0x2C) |= 2;
        SS8(0x2C) |= 8;
        DAT_8c174e50 = 3;
        if (g_mode_prev != 10) {
            ships_q[0]->flags0 |= 8;
            ships_q[0]->flags0 |= 2;
            player_dir_q[0] &= 0x8F;
            player_dir_q[1] &= 0x8F;
            ships_q[1]->flags0 |= 8;
            ships_q[1]->flags0 |= 2;
            player_dir_q[2] &= 0x8F;
            player_dir_q[3] &= 0x8F;
        }
        snd_shot_play(0, 21);
    }
}

/* 8C08F788: the clear bonus's update (a task on list 0, work 0x4C, the result's work): REMAIN BONUS, then PLAYER
   STOCK * 500000 (each ship in stock gives 500000, and the score is kept as the record's), and ends after 150
   frames and a fade out */
void clear_bonus_update(void *work)
{
    Result *w = work;

    switch (U8(w->state)) {
    case 0:
        w->timer = 0;
        w->state++;
        break;
    case 1:
        if (++w->timer > 90) {
            w->timer = 0;
            w->state++;
        }
        break;
    case 2:
        w->alpha = 255;
        banner_create(0.0f, -20.0f, 1.0f, w, "REMAIN BONUS");
        w->timer = 0;
        snd_midi_play(0, 27);
        w->state++;
        break;
    case 3:
        if (++w->timer > 45) {
            w->timer = 0;
            w->state++;
        }
        break;
    case 4:
        banner_create(0.0f, 20.0f, 1.0f, w, "PLAYER STOCK * 500000");
        if ((DAT_8c174e4c & 1) != 0) {
            score_add(0, SS8(2) * 500000);
            SS32(0x78) = SS32(0x68);
        }
        if ((DAT_8c174e4c & 2) != 0) {
            score_add(1, SS8(3) * 500000);
            SS32(0xA8) = SS32(0x6C);
        }
        w->timer = 0;
        snd_midi_play(0, 25);
        w->state++;
        break;
    case 5:
        if (w->timer++ > 150) {
            if (w->alpha == 0) {
                task_end(w);
            } else {
                w->alpha -= 5;
            }
        }
        break;
    }
}

/* 8C08F928: the clear bonus (task clear_bonus_update, no draw, work 0x4C, list 0), unless the stage does not
   allow it; the ships and the controls are held as result_create holds them */
void clear_bonus_create(void)
{
    Result *w;

    if (SS8(0x29) == 0) {
        w = task_create(clear_bonus_update, 0, 0x4C, 0);
        if (w != 0) {
            w->timer = 0;
            w->state = 0;
            w->alpha = 255;
            w->fading = 0;
        }
        SS8(0x2C) |= 2;
        SS8(0x2C) |= 8;
        DAT_8c174e50 = 3;
        ships_q[0]->flags0 |= 8;
        ships_q[0]->flags0 |= 2;
        player_dir_q[0] &= 0x8F;
        player_dir_q[1] &= 0x8F;
        ships_q[1]->flags0 |= 8;
        ships_q[1]->flags0 |= 2;
        player_dir_q[2] &= 0x8F;
        player_dir_q[3] &= 0x8F;
    }
}

/* 8C08F9E8: the boss timer's draw: TIME and the count, 24 frames of every 32 (not when the stage allows none) */
void boss_timer_draw(void *work)
{
    BossTimer *w = work;

    if ((SS8(0x28) & 2) == 0 && (w->frames & 0x1F) < 24) {
        text_draw(0x200, "TIME", (SpritePos *)&w->label, 0);
        text_draw(0x200, w->text, (SpritePos *)&w->number, 0);
    }
}

/* 8C08FA48: the boss timer's update: the two texts slide in; it waits for the boss to start it (*start), then
   counts the seconds down (60 frames each) until *end is set by the boss (the seconds left go to the bonus) or the
   count runs out (then it sets *end); then shows the end for 256 frames. Ends with its boss */
void boss_timer_update(void *work)
{
    BossTimer *w = work;
    Float x;

    if (((Task *)w->owner)[-1].dying == 0) {
        if (w->angle < 0x4000) {
            w->angle += 0x180;
            if (w->angle > 0x4000) {
                w->angle = 0x4000;
            }
            x = njCos(w->angle) * 120.0f;
            side_pos(0, (NJS_POINT2 *)&w->label, x + 416.0f, 72.0f);
            side_pos(0, (NJS_POINT2 *)&w->number, x + 464.0f, 72.0f);
        }
        switch (w->state) {
        case 0:
            if (*w->start != 0) {
                w->state++;
            }
            break;
        case 1:
            if (*w->end == 0) {
                w->sub--;
                if (w->sub == 0) {
                    sprintf(w->text, "%d", w->count);
                    if (w->count == 0) {
                        w->state++;
                        *w->end = 1;
                    } else {
                        w->count--;
                        w->sub = 60;
                    }
                }
            } else {
                bonus_add(w->count + 1);
                w->state++;
            }
            break;
        case 2:
            w->frames++;
            if (w->frames >= 0x100) {
                task_end(w);
                return;
            }
            break;
        }
        DAT_8c200de8 = w->count | (w->count << 16);
    } else {
        task_end(w);
    }
}

/* 8C08FBA0: makes a boss timer (task boss_timer_update/boss_timer_draw, work 0x34, list 4) for a boss, the two
   bytes it starts and ends by, and the seconds to count */
void boss_timer_create(void *owner, Uint8 *start, Uint8 *end, Uint16 count)
{
    BossTimer *w;

    w = task_create(boss_timer_update, boss_timer_draw, 0x34, 4);
    if (w != 0) {
        w->owner = owner;
        w->start = start;
        w->end = end;
        w->state = 0;
        w->count = count;
        w->sub = 60;
        sprintf(w->text, "%d", w->count);
        w->label.z = 1.0017f;
        w->number.z = 1.0017f;
        w->angle = 0;
        w->frames = 0;
        DAT_8c200de8 = w->count | (w->count << 16);
    }
}

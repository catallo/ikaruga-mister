/* result.h: the stage's result screen and what goes with it (match/src/result.c): the boss-destroy bonus and
   the time it counts, the lines of text that appear one by one (a "banner": a task on list 4), the screen's
   state machine (a task on list 0, work 0x4C) and the clear bonus that follows the last stage (REMAIN BONUS,
   PLAYER STOCK * 500000). The scripts call result_create (8C08F630) as a stage ends. */
#ifndef RESULT_H
#define RESULT_H

#include "sdk.h"
#include "sprite.h"

/* a banner's work: 0x20 bytes after the task header (banner_create): a line of text at a place on the screen,
   drawn with the colour's alpha of the result it belongs to; it ends with that result */
typedef struct Banner {
    Uint32 unk_00;
    struct Result *owner;           /* +0x04: the result's work (its alpha is the banner's; it ends when that ends) */
    SpritePos pos;                  /* +0x08: x, y (side_pos: the screen's), z 1.0019, and the scale (x, y) */
    char *text;                     /* +0x1C */
} Banner;

/* the result screen's work (and the clear bonus's): 0x4C bytes after the task header */
typedef struct Result {
    Uint8 state;                    /* +0x00: 0 start, 1 wait 90, 2 BOSS DESTROY BONUS, 3 wait 45, 4 the bonus, ... 14
                                       the end (150 frames, then fade out), 15 */
    Uint8 rank;                     /* +0x01: the play rank: 0-11 S++ to C, 12 DOT EATER!, 13 DOT EATERS! */
    Uint8 alpha;                    /* +0x02: the banners' alpha: up by 5 to 255 (states 0-12), down by 5 at the end */
    Uint8 level;                    /* +0x03: the screen's darkness (fade_set), up to target by 1 a frame while fading */
    Uint8 fading;                   /* +0x04: 1 while the screen darkens to target */
    Uint8 target;                   /* +0x05: the darkness to reach: 255, or 100 in the practice (scene 10) */
    Uint8 players;                  /* +0x06: which players are in (DAT_8c174e4c's) */
    Uint8 pad_07;
    Uint16 timer;                   /* +0x08: frames in the state */
    char bonus_text[16];            /* +0x0A: the boss-destroy bonus's points */
    char score_text[16];            /* +0x1A: the stage's score */
    char chain_text[18];            /* +0x2A: "(MAX n CHAIN)" or "(MAX n/m CHAIN)" */
    NJS_POINT3 pos;                 /* +0x3C: x 288, y 96, z 1.0019 (the draw's sprites: a SpritePos without the scale) */
    Uint32 *ranks;                  /* +0x48: the stage's rank limits (the score for each rank, high to low, then 0) */
} Result;

/* the boss's time counter (boss_timer_create): its work 0x34 bytes after the task header */
typedef struct BossTimer {
    void *owner;                    /* +0x00: the boss's work: when it is ending, so is this */
    Uint8 *start;                   /* +0x04: a byte of the boss that is not 0 once the count is to begin */
    Uint8 *end;                     /* +0x08: a byte set (by the boss when it is destroyed, or here at 0) to end it */
    Uint8 state;                    /* +0x0C: 0 waits for start, 1 counts, 2 shows the end for 256 frames */
    Uint8 pad_0d;
    Uint16 frames;                  /* +0x0E: frames of the end; also the draw's blinking */
    Uint16 count;                   /* +0x10: the seconds left */
    Uint16 sub;                     /* +0x12: frames to the next second: 60 */
    NJS_POINT3 label;               /* +0x14: where TIME goes (side_pos, z 1.0017) */
    NJS_POINT3 number;              /* +0x20: where the count goes */
    Sint32 angle;                   /* +0x2C: the two slide in along a sine: 0 to 0x4000, up by 0x180 a frame */
    char text[4];                   /* +0x30: the count as text */
} BossTimer;

extern Uint16 DAT_8c1ffddc;         /* the boss-destroy bonus: seconds left when the boss went, in 10000 points */
extern Uint8 DAT_8c200dec;          /* 1: the bonus is kept (not made 0) when the result screen opens */
extern Uint32 DAT_8c200de8;         /* the boss's seconds left, twice (low and high half) */

void bonus_keep_set(Uint8 keep);
void bonus_reset(void);
void bonus_add(Sint16 n);
void banner_draw(void *work);
void banner_update(void *work);
void banner_create(Float x, Float y, Float scale, Result *owner, char *text);
void result_rank_pick(Result *w, Uint32 score);
void result_draw(void *work);
Sint32 result_step(Result *w);
void result_update(void *work);
void result_create(Uint32 *ranks);
void clear_bonus_update(void *work);
void clear_bonus_create(void);
void boss_timer_draw(void *work);
void boss_timer_update(void *work);
void boss_timer_create(void *owner, Uint8 *start, Uint8 *end, Uint16 count);

#endif

/* stage3_fx.h: the stage 3 script's commands and the tasks they make (match/src/stage3_fx.c): the ships' pair (its
   flag for the blink, 8C0D5484), the pause or the pulse (stage3_fx_make), the captions (a pair of sprites that fades in
   and out) and the stage's timer that takes a player. */
#ifndef STAGE3_FX_H
#define STAGE3_FX_H

#include "sdk.h"
#include "sprite.h"

typedef struct Stage3Ships {        /* the stage 3 ships' work, 0xC bytes (stage3_ship_make; its draw 8C0D51F0 is another file's) */
    Sint32 angle_x;                 /* +0: njRotateX's angle */
    Sint32 angle_z;                 /* +4: njRotateZ's angle */
    Uint16 shown[2];                /* +8: each part's sprite (0x50200) is drawn when its halfword is not 0 */
} Stage3Ships;

typedef struct Stage3Caption {      /* a caption's work, 0xC bytes (stage3_caption_make) */
    SpritePos *place;               /* +0: where its two sprites are drawn (one of three fixed places) */
    Uint32 sprite;                  /* +4: the sprite (bank << 16 | set << 8 | sprite); the second one is sprite + 1 */
    Uint16 frames;                  /* +8: the frames it lasts */
    Uint16 count;                   /* +10: the frames it has lasted */
} Stage3Caption;

void stage3_ship_make(void);                        /* 8C0D5458: the ships' task (no shown parts) */
void stage3_ship_flag_set(Sint32 on);               /* 8C0D5484: DAT_8c200e20 = on (the ships' blink) */
void stage3_fx_make(Sint32 kind, Uint32 frames);    /* 8C0D5694: kind 0 the pause, 1 the pulse; other kinds nothing */
void stage3_pause_count(void *work);                /* 8C0D55B4: the pause's count (a draw): at 0 pause_end and task_end */
void stage3_pulse_update(void *work);               /* 8C0D5678: the pulse's count down; at 0 task_end */
void stage3_pulse_draw(void *work);                 /* 8C0D55DC: the pulse's sprite, its alpha and scale by its count */
void stage3_caption_make(Uint32 id, Uint16 frames); /* 8C0D5530: a caption's task (update 8C0D550C, draw 8C0D5490) */
void stage3_caption_update(void *work);             /* 8C0D550C: a caption's count up; past its frames task_end */
void stage3_caption_draw(void *work);               /* 8C0D5490: a caption's two sprites, faded in and out */
void stage3_timer_make(Sint32 frames);              /* 8C0D571C: the stage's timer (update 8C0D56F0) */
void stage3_timer_update(void *work);               /* 8C0D56F0: the timer's frames down; at 0 players_dec_26 and task_end */

#endif

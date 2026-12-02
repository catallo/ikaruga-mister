/* s1_dusk.h: stage 1's dusk (match/src/s1_dusk.c): at stage position 7000 the script calls dusk_begin, which makes a
   banner task (FUN_8c09e6c0's, ended after 600 frames) and the dusk task: at 7500 it scrolls the sky, speeds it up
   and slows it, and when the stage's flag +0x35 is clear it turns the fog orange (dusk_fog) and sets the camera
   rolling to and fro. Its draw is FUN_8c09e7d4 (another file's). */
#ifndef S1_DUSK_H
#define S1_DUSK_H

#include "sdk.h"

/* the dusk task's work, 0x14 bytes (list 0) */
typedef struct DuskTask {
    Uint8 state;                    /* +0x00: 0 waits for stage position 7500, 1 speeds up, 2 slows, 3 waits, 4 rolls */
    Uint8 pad[3];
    Sint32 roll_ang;                /* +0x04: the camera's roll (an angle), by roll_speed a frame in state 4 */
    Sint32 roll_speed;              /* +0x08: up by 1 on every other frame to 0x38 */
    Float scroll;                   /* +0x0C: the sky's place, by scroll_speed a frame, taken back by 200 above 200 */
    Float scroll_speed;             /* +0x10 */
} DuskTask;

/* the banner task's work (FUN_8c09e6c0's, 0x2C bytes, list 4): only the count is known here */
typedef struct BannerTask {
    Uint8 unk_00, unk_01;
    Uint16 count;                   /* +0x02: frames */
} BannerTask;

void dusk_fog(void);                        /* 8C09E9D8 */
void dusk_start(void);                      /* 8C09EA74 */
void dusk_update(void *work);               /* 8C09EA90 */
void dusk_create(void);                     /* 8C09EBC4 */
void dusk_banner_init(void *work);          /* 8C09EC00 */
void dusk_banner_update(void *work);        /* 8C09EC10 */
void dusk_banner_create(void);              /* 8C09EC38 */
void dusk_begin(void);                      /* 8C09EC50 */

#endif

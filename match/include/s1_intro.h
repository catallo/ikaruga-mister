/* s1_intro.h: stage 1's opening (match/src/s1_intro.c): intro_begin (a script call) puts the stage at position
   575.2 and the ships in; intro_update is the opening's director (a task on list 5, work 0x148, made by FUN_8c09fedc
   and drawn by FUN_8c09fd10, which are another file's): it flies the camera along the stage's path, brings the
   ships in, fades the fog and the lights, and throws the stars (intro_star_*) and spins (spin_create) of the
   opening. A banner (intro_banner_*) fades in and out over three sprites. */
#ifndef S1_INTRO_H
#define S1_INTRO_H

#include "sdk.h"
#include "path.h"
#include "light.h"

/* the director's work (0x148 bytes, a task on list 5; the task's create routine, FUN_8c09fedc, sets most of it) */
typedef struct IntroTask {
    Uint8 state;                    /* +0x00: 0 waits for position 1050, 1 for 1125, 2 for the camera to be on, 3 for frame 500 */
    Uint8 pad_01;
    Uint16 timer;                   /* +0x02: frames the director has run (not counted while delay runs) */
    Float blend;                    /* +0x04: how far the camera's angles follow the stage's path: 0 to 1 */
    Float dist;                     /* +0x08: the distance along the path (the stage position's, up to its length) */
    Float speed;                    /* +0x0C: dist's step a frame; from state 1 it slows by 0.03 to 0 */
    Path *path;                     /* +0x10: the opening's path */
    Angle ang[3];                   /* +0x14: its angles at dist (path_eval's) */
    Sint32 extra;                   /* +0x20: its fourth number */
    NJS_POINT3 pos;                 /* +0x24: its place */
    Uint8 unk_30[4];
    Uint8 delay;                    /* +0x34: frames to count down before the end (fade to black); 0 while it plays */
    Sint8 pl[2];                    /* +0x35: the ship (0, 1: which entry of the start places) of each player, -1: out */
    Uint8 unk_37;
    Float fog_from_far;             /* +0x38: the fog's range, far and near, and colour, it fades from */
    Float fog_from_near;            /* +0x3C */
    Uint8 fog_from_rgb[3];          /* +0x40 */
    Uint8 fog_state;                /* +0x43: 0 takes the fog as it is, 1 waits for frame 270 to set where it goes, 2 goes, 3 settles the lights */
    Float fog_to_far;               /* +0x44 */
    Float fog_to_near;              /* +0x48 */
    Uint8 fog_to_rgb[3];            /* +0x4C */
    Uint8 unk_4f;
    Float fog_t;                    /* +0x50: how far the fog is from its first values to the second: 0 to 1 */
    Uint8 unk_54[0x68 - 0x54];
    Uint8 flash_state;              /* +0x68: 0 waits for frame 100, 1 runs to 295 (a glow of lights), 2 done */
    Uint8 flash_alpha;              /* +0x69: up by 1 to 255 in state 1 */
    Uint8 unk_6a[2];
    Float flash_a;                  /* +0x6C: flash_b * 0.075 */
    Float flash_b;                  /* +0x70: 2.0 at frame 100, up by 0.0075 to 4 */
    Uint8 star_alpha;               /* +0x74: the stars' alpha (intro_star_create's), 2 down a frame after 340 */
    Uint8 unk_75[3];
    Float star_scale;               /* +0x78: the stars' spread, down by 0.125 to 20 */
    LightSet light_from;            /* +0x7C: the lights the opening fades through (set at the end of the fog's state 2) */
    LightSet light_to;              /* +0xB0 */
    Float glow;                     /* +0xE4: the light's reach, grows 1 a frame to 50, 5 after */
    Uint8 glow_on;                  /* +0xE8: 1 from frame 270 till glow_dir is down to 2 */
    Uint8 unk_e9[3];
    Float glow_dir;                 /* +0xEC: 15, down by 0.75 a frame while glow_on */
    Uint8 spin_stop;                /* +0xF0: spin_create's stop byte */
    Uint8 unk_f1[3];
    Float spin_a;                   /* +0xF4: the spins' offset, up by 2.25 a frame */
    Float spin_b;                   /* +0xF8: their scale, down to 0.075 by 0.00125 */
    Float spin_c;                   /* +0xFC: their other number, up to 0.0175 by 6.25e-05 */
    Float spin_matrix[16];          /* +0x100: the matrix the spins turn in */
    Uint8 ship_state;               /* +0x140: 1 while the ships roll in, then 2 */
    Uint8 unk_141[3];
    Sint32 ship_ang;                /* +0x144: the ships' roll's angle: up by 192 a frame to 0x6000 */
} IntroTask;

/* a star (list 0, work 0x14) */
typedef struct IntroStar {
    Uint8 alpha;                    /* +0x00 */
    Uint8 pad[3];
    NJS_POINT3 pos;                 /* +0x04 */
    Float speed;                    /* +0x10: z's step: -6.25 to -1.25 */
} IntroStar;

/* the banner (list 0, work 0x10) */
typedef struct IntroBanner {
    Float x, y, z;                  /* +0x00: the sprites' place (252, 240) and 1.0019 */
    Uint16 count;                   /* +0x0C: frames held at full */
    Uint8 state;                    /* +0x0E: 0 fades in, 1 holds for 181 frames, 2 fades out */
    Uint8 alpha;                    /* +0x0F */
} IntroBanner;

void intro_banner_draw(void *work);         /* 8C09EC6C */
void intro_banner_update(void *work);       /* 8C09ECD8 */
void intro_banner_create(void);             /* 8C09ED44 */
void intro_star_draw(void *work);           /* 8C09EDAC */
void intro_star_update(void *work);         /* 8C09EE18 */
void intro_star_create(Uint8 alpha, Float z, Float scale);      /* 8C09EE44 */
void intro_begin(void);                     /* 8C09EEC4 */
void intro_update(void *work);              /* 8C09EF80 */

#endif

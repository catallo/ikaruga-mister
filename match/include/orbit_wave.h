/* orbit_wave.h: the arms' wave (orbit_wave_update, orbit_wave_make: a task that makes three arms from a stage record,
   then waits and makes three more on the other side) and stage 1's serpent segments (match/src/orbit_wave.c): a
   segment is a task (serpent_seg_update, serpent_seg_draw, 0x70 bytes, list 4) that takes the place of one of a
   serpent's segments, shoots at its own place every 16 frames while its serpent is past the swing in, and bursts when
   its hit points are gone. serpent_draw is a serpent's draw (its own matrix, its model, its hit object). */
#ifndef ORBIT_WAVE_H
#define ORBIT_WAVE_H

#include "sdk.h"
#include "collide.h"
#include "stage_enemy.h"
#include "serpent.h"

/* the wave's record: the stage record pod_spawn makes an arm from (0x40 bytes, the EnemyRec's layout) */
typedef struct WaveRec {
    Float pos[3];                   /* +0x00: its place: x 20 or -20, y 40, z 0 */
    Uint32 unk_0c;                  /* +0x0C: 0 */
    Uint32 unk_10;                  /* +0x10: 0x8000 */
    Uint32 unk_14;                  /* +0x14: 0 */
    EnemyPath path;                 /* +0x18: vel (0, -0.4, 0), amp (+-0.01: negated for the other side), off 0 */
    Uint32 unk_2c[3];               /* +0x2C: 0 */
    EnemyTail tail;                 /* +0x38: tail.unk_00 is toggled for the other side */
} WaveRec;

/* the wave's work (0x44 bytes, list 3, no draw): a round of three arms, then the other side */
typedef struct OrbitWave {
    Uint8 state;                    /* +0x00: 0 makes the arms; 1 turns the wave to the other side (or ends it past 1150) */
    Uint8 count;                    /* +0x01: the arms made in this round (3 goes to state 1) */
    Uint16 timer;                   /* +0x02: frames: an arm is made when it reads 20; then it is 0 */
    WaveRec rec;                    /* +0x04 */
} OrbitWave;

/* a serpent segment's work (0x70 bytes): its hit object (serpent_seg_update's stage bar, kill and hit points) and
   its place, angles and shot routine */
typedef struct SerpentSeg {
    HitObj hit;                     /* +0x00: team (the serpent's team, bit 0 picks the shot's sprite), hp (0: bursts) */
    Float pos[3];                   /* +0x40: its place (x, y; z is zeroed by the draw) */
    Sint32 unk_4c;                  /* +0x4C: 0 */
    Sint32 ang_y;                   /* +0x50: its turn about y (the draw) */
    Sint32 ang_z;                   /* +0x54: its turn about z (the segment's w from serpent_seg_make) */
    Uint8 shots;                    /* +0x58: counts up each shot routine: a shot when its low nibble is 0 */
    Uint8 unk_59[3];
    Serpent *serp;                  /* +0x5C: the serpent it is a segment of */
    Float row[3];                   /* +0x60: its place in the serpent's row (the table's first three floats) */
    void (*fn)(void *);             /* +0x6C: its shot routine (serpent_seg_shot_a or _b), or 0 */
} SerpentSeg;

void orbit_wave_update(void *work);
void orbit_wave_make(NJS_POINT3 *pos);
void serpent_seg_draw(void *work);
void serpent_seg_update(void *work);
void serpent_seg_make(Serpent *s, Sint32 zero, Float *row, Uint32 w, void (*fn)(void *));
void serpent_seg_shot_a(void *work);
void serpent_seg_shot_b(void *work);
void serpent_draw(void *work);

#endif

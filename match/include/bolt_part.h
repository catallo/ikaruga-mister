/* bolt_part.h: the bolt parts (match/src/bolt_part.c): parts made by FUN_8c0d4908 (a task of list 3, its work 0x94
   plus the room its count is in, pointed to by +0x90). Each shoots bolts at the ship (bolt_aim_b) or sways, and
   has a maker (its source record in) and its step (+0x8C). */
#ifndef BOLT_PART_H
#define BOLT_PART_H

#include "sdk.h"
#include "part.h"

/* a bolt part's work: the header of a part (0x68 bytes), then its fields; the count is the room at +0x90 */
typedef struct BoltPart {
    Part p;                         /* +0x00: the part (place +4, velocity +0x10, turn +0x20 the aim angle, hit +0x28) */
    Uint8 fired;                    /* +0x68: 1 once a bolt has been shot (set by the shot and the sway) */
    Uint8 unk_69;
    Uint8 phase;                    /* +0x6A: the step's phase */
    Uint8 flag;                     /* +0x6B: 1 while the sway is shooting, else 0 */
    Float unk_6c;                   /* +0x6C: 0 when a phase changes */
    Uint32 unk_70;
    NJS_POINT3 bolt_pos;            /* +0x74: the place a bolt is shot from (bolt_aim_b's pos) */
    Uint32 unk_80[3];
    Sint32 (*step)(void *work);     /* +0x8C: the caller's routine, called each frame (bolt_shot_step etc.) */
    Uint16 *count;                  /* +0x90: the room's count (the step's frames) */
} BoltPart;

/* FUN_8c0d4908 (not named here): makes the part's task from src (its room of 2 bytes) */
void *FUN_8c0d4908(Sint32 *src, Sint32 room);

Sint32 bolt_shot_step(void *work);
void bolt_shot_make(Sint32 *src);
Sint32 bolt_sway_step(void *work);
void bolt_sway_make(Sint32 *src);
Sint32 bolt_rise_step(void *work);
void bolt_rise_make(Sint32 *src);

#endif

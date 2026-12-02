/* body.h: an enemy's body and its parts (match/src/body.c). body_create makes the enemy task of 0x138 bytes (list 4,
   update 8C0935E4, draw 8C092E5C: not yet named) and body_make_full / body_make_half make one at scale 1.0 or 0.5. A
   part (part_init and its wrappers) is set up from 6 numbers and made or set as a hit object (obj_make, obj_init),
   and part_move steps it by its speed. */
#ifndef BODY_H
#define BODY_H

#include "sdk.h"
#include "lbeam.h"

void lbeam_make_full(Sint32 p1, Sint32 p2, Sint32 p3, Sint32 p4, Sint32 p5);     /* 8C093B60 */
void lbeam_make_half(Sint32 p1, Sint32 p2, Sint32 p3, Sint32 p4, Sint32 p5);     /* 8C093B88 */
void lbeam_make(Float scale, Uint8 a, Uint8 side, Sint32 c, Sint32 d, Sint32 e, Sint32 f, Uint8 g);  /* 8C0939E4 */
void part_init(Uint8 make, Uint8 *work, Sint32 *src, Uint32 p4, Sint32 p5, Sint32 p6);  /* 8C093BB4 */
void part_make(Uint8 *work, Sint32 *src, Uint32 p3, Sint32 p4, Sint32 p5);             /* 8C093C3C */
void part_setup(Uint8 *work, Sint32 *src, Uint32 p3, Sint32 p4, Sint32 p5);            /* 8C093C5C */
void part_move(Float *w);                                                              /* 8C093C7C */

#endif

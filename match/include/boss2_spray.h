/* boss2_spray.h: the sprays of the second boss's far pieces (match/src/boss2_spray.c): a far piece (boss2_far.h) whose step
   (boss2_spray_update) counts its frames and, every 32 frames once it is in view, throws a spray (boss2_spray_spawn: a part_a
   of 4 bytes of room, its step boss2_spray_child, its owner kept in its room). */
#ifndef BOSS2_SPRAY_H
#define BOSS2_SPRAY_H

#include "sdk.h"
#include "boss2_far.h"

Boss2Far *boss2_spray_make(Sint32 *spec);                   /* 8C0AB9E8 */
Sint32 boss2_spray_update(void *work);                      /* 8C0AB940 */
void boss2_spray_spawn(Sint32 *src, void *owner);          /* 8C0AB8DC */
Sint32 boss2_spray_child(void *work);                       /* 8C0AB744 */

#endif

/* boss2_drop.h: the drops of the second boss's far pieces (match/src/boss2_drop.c): a far piece (boss2_far.h) whose step
   (boss2_drop_update) counts its frames and, at 1 with its counter at 0, throws a drop (boss2_drop_spawn: a part_a of 4 bytes
   of room, its step boss2_drop_child, its owner kept in its room). */
#ifndef BOSS2_DROP_H
#define BOSS2_DROP_H

#include "sdk.h"
#include "boss2_far.h"

Boss2Far *boss2_drop_make(Sint32 *spec);                    /* 8C0AB69C */
Sint32 boss2_drop_update(void *work);                       /* 8C0AB5E8 */
void boss2_drop_spawn(Sint32 *src, void *owner);            /* 8C0AB584 */
Sint32 boss2_drop_child(void *work);                        /* 8C0AB48C */

#endif

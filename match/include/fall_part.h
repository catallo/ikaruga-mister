/* fall_part.h: a falling part (match/src/fall_part.c) */
#ifndef FALL_PART_H
#define FALL_PART_H

#include "sdk.h"
#include "part.h"

Sint32 fall_step(void *work);           /* 8C0AC7BC */
PartC *fall_make(Sint32 *src);          /* 8C0AC7E8 */

#endif

/* shower.h: the showers, falling parts from a record (match/src/shower.c) */
#ifndef SHOWER_H
#define SHOWER_H

#include "sdk.h"

Sint32 shower_step(void *work);             /* 8C0AEBDC */
void shower_make(Sint32 *spec);             /* 8C0AEC30 */
void shower_grid_make(Sint32 *spec);        /* 8C0AF2F8 */

#endif

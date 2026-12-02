/* watch.h: the watch lists (match/src/watch.c): four lists of the works a stage event has started (up to 256 each),
   whose tasks end on their own; the reaper task (watch_update, list 3) takes out those that have ended */
#ifndef WATCH_H
#define WATCH_H

#include "sdk.h"

void watch_add(Uint32 slot, void *work);
void watch_remove(Uint32 slot, Uint32 index);
void watch_update(void *work);
void watch_create_q(void);
Uint8 watch_count(Uint32 slot);

#endif

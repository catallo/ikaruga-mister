/* rank_timeout.h: the ranking's timeout task (match/src/rank_timeout.c): it leaves the ranking after 60 seconds or a press. */
#ifndef RANK_TIMEOUT_H
#define RANK_TIMEOUT_H

#include "sdk.h"

void rank_timeout_update(void *work);                   /* 8C0D3260 */
void rank_timeout_make(void);                           /* 8C0D32D4 */

#endif

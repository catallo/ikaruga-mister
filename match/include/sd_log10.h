/* sd_log10.h: the sound library's base-10 logarithm (match/src/sd_log10.c) */
#ifndef SD_LOG10_H
#define SD_LOG10_H

#include "sdk.h"
#include "nj_3d_libm.h"             /* c_errno */

Float _in_log10s(Float x);          /* 8C076800: the C library's log10 (x in fr4, the result in fr0) */
Float sd_log10_checked(Float x);    /* 8C074E68 */

#endif

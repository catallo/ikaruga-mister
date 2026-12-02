/* nj_mot_interp.h: the motion interpolation (match/src/nj_mot_interp.c) */
#ifndef NJ_MOT_INTERP_H
#define NJ_MOT_INTERP_H

#include "sdk.h"

Sint32 njGetMotionFloat3(Float *out);                                               /* 8C059034 (Sega's _njGetMotionFloat3) */
Sint32 njGetMotionSangle3(Sangle *out);                                             /* 8C0591BA (_njGetMotionSangle3) */
void njMotionIntLinearF3(const NJS_MKEY_F *keys, Uint32 count, Float frame, Float *out);       /* 8C0592F2 */
void njMotionIntLinearSA3(const NJS_MKEY_SA *keys, Uint32 count, Float frame, Sangle *out);    /* 8C05949A */
void njMotionIntOverhauserF3(const NJS_MKEY_F *keys, Uint32 count, Float frame, Float *out);   /* 8C0595D0 */

#endif

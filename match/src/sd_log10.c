/* sd_log10.c: the sound library's base-10 logarithm, as the game takes it for a stream's pitch (sdPstmCalcHzToBaseNote):
   the C library's log10 (in_log10s), which sets c_errno when its result is an infinity or a NaN, as the other
   float routines of the library do (nj_3d_libm.c). */
#include "sd_log10.h"

/* 8C074E68 sd_log10_checked: log10 of x (in_log10s); an infinity sets c_errno to 0x44C, a NaN to 0x44D */
Float sd_log10_checked(Float x)
{
    union { Float f; Uint32 u; } v;

    v.f = _in_log10s(x);
    if ((v.u & 0x7F800000) == 0x7F800000) {
        if ((v.u & 0x007FFFFF) == 0)
            c_errno = 0x44C;
        else
            c_errno = 0x44D;
    }
    return v.f;
}

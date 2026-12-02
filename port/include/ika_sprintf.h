/* force-included in the game's C (Makefile): the game's "sscanf" is 8C074D0C, which is the C library's sprintf (the
   SDK object calls it sscanf; it formats into memory). host/lib.c's ika_sprintf. The C library's own header is read
   first, since it defines sscanf itself (as __isoc99_sscanf) */
#include <stdio.h>
#undef sscanf
#define sscanf ika_sprintf
int ika_sprintf(char *buf, const char *fmt, ...);

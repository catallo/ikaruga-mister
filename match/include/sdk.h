/* sdk.h: Sega's libraries, from the SDK's own headers (Kunoichi 2.02's: tools/cw.sh gives the paths), and the
   C library routines the game calls that those do not declare */
#ifndef SDK_H
#define SDK_H

#include <shinobi.h>
#include <Ninja.h>

float atan2f(float y, float x);     /* 8C077FC0 */
void nuInitTextureBuffer(Sint8 *buf, Int size);   /* the SDK's NuTexture.h, not reached by the others */

#endif

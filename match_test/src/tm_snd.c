/* tm_snd.c: the test program's sound, ended (tm_snd.h): Sega's sound library closed as the program leaves. */
#include "sdk.h"
#include "tm_snd.h"

extern void sdSysFinish(void);

/* 8C04DBC0: the sound library closed */
void tm_snd_finish(void)
{
    sdSysFinish();
}

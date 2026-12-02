/* nlc_jamma_none.c: the JAMMA I/O board's information when no board answers at start (nlaJAMMAInit finds none): the
   output port's bytes are cleared and the direction byte is set (0x77, as the boot sets it), and node 0 takes the
   ID string the board's read left at DAT_8c13c9dc (up to its NUL, at most 128 bytes) with the default switch and coin
   settings. */
#include "nlc_jamma_none.h"

/* 8C074C94 nlaJAMMANoNodeInfo: the outputs cleared, the direction set, node 0's name copied, its defaults set */
void nlaJAMMANoNodeInfo(void)
{
    NLA_JAMMA_INFO *inf;
    char *dst, *src;

    DAT_8c13bae8 = 0;
    DAT_8c13bae9 = 0;
    DAT_8c13baea = 0;
    DAT_8c13baeb = 0x77;
    inf = &nlaJAMMAInfo[0];
    dst = inf->IDCode;
    src = DAT_8c13c9dc;
    while (dst < inf->IDCode + 128) {
        *dst = *src;
        if (*src == 0)
            break;
        dst++;
        src++;
    }
    inf->Switch[0] = 2;
    inf->Switch[1] = 11;
    inf->Switch[2] = 2;
    inf->Coin = 2;
    inf->Analog = 8;
    inf->CommandFormatVersion = 0;
}

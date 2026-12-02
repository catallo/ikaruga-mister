/* sd_a_bank.c: the sound bank's header test (sdBankIsHeader) and the check sum of its data as it is downloaded
   (sdBankDownloadCalculateCheckSum, Sega's sg_sd2). A bank's data ends with a 4-byte check word, 12 bytes before
   its end (counted from the bank's size); the sum of the bytes before it must equal that word. The interrupt mask
   is raised while the library's state is read, as Sega's code does. */
#include "sd_a_bank.h"
#include "sd_a_imask.h"

extern void *memcpy();          /* 8C074F60 */

/* 8C05DB40: sets *is_header to 1 when the data starts with one of the bank headers ('SFOB', 'SFPB', 'SMDB', 'SMPB',
   'SMSB', 'SOSB' as their words) and its byte 4 is 2, else 0; returns 0, or 0xD000001 when the library is not
   started, 0x7000203 for null data */
Sint32 sdBankIsHeader(void *data, Sint32 *is_header)
{
    Sint32 err = 0;
    Uint32 old;
    Uint32 w;

    SD_A_IMASK_MAX(old);
    *is_header = 0;
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (data == 0) {
        err = 0x7000203;
    } else {
        w = *(Uint32 *)data;
        if (w == 0x424F4653u || w == 0x42504653u || w == 0x42444D53u || w == 0x42504D53u || w == 0x42534D53u ||
            w == 0x42534F53u) {
            if (((Uint8 *)data)[4] == 2) *is_header = 1;
        }
    }
    SD_A_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdBankIsHeader, err);
    return err;
}

/* 8C05DA5C: adds the n bytes of data to the library's sum and count (sd_state +0x454, +0x458); when the count reaches
   the bank's size minus 12, the 4 bytes that follow compared with the sum (0x9000006 when they differ), and the loop
   ends. Returns 0 or 0x9000006 */
Sint32 sdBankDownloadCalculateCheckSum(Uint8 *data, Sint32 n)
{
    Sint32 err = 0;
    Sint32 i = 0;
    Uint32 old;
    Uint32 word;            /* the check word in the data */
    Uint8 b;

    SD_A_IMASK_MAX(old);
    if (n > 0) {
        do {
            b = *data++;
            *(Uint32 *)((Uint8 *)sd_state + SD_STATE_BANK_SUM) += (Uint32)b;
            *(Sint32 *)((Uint8 *)sd_state + SD_STATE_BANK_COUNT) += 1;
            if (*(Sint32 *)((Uint8 *)sd_state + SD_STATE_BANK_COUNT) ==
                *(Sint32 *)((Uint8 *)sd_state + SD_STATE_BANK_SIZE) - 12) {
                memcpy(&word, data, 4);
                if (*(Uint32 *)((Uint8 *)sd_state + SD_STATE_BANK_SUM) != word) err = 0x9000006;
                break;
            }
            i++;
        } while (!(i >= n));    /* written so the game's compare (cmp/ge) is the last one before the restore of SR */
    }
    SD_A_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdBankDownloadCalculateCheckSum, err);
    return err;
}

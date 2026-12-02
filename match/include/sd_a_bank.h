/* sd_a_bank.h: the sound bank downloads (Sega's sdBank* routines, sg_sd2): the bank header test and the check sum of a
   bank's data as it is downloaded. The library state's download fields are read by offset (sd_state, sd_memblk.h). */
#ifndef SD_A_BANK_H
#define SD_A_BANK_H

#include "sd_memblk.h"

#define SD_STATE_BANK_SIZE   0x444  /* the bank's size: the check word is the 4 bytes 12 before its end */
#define SD_STATE_BANK_SUM    0x454  /* the running sum of the bytes downloaded so far */
#define SD_STATE_BANK_COUNT  0x458  /* the number of bytes downloaded so far */

Sint32 sdBankIsHeader(void *data, Sint32 *is_header);
Sint32 sdBankDownloadCalculateCheckSum(Uint8 *data, Sint32 n);

#endif

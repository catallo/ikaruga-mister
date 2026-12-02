/* sd2_snd.h: the sound library's sound-wide routines (match/src/sd2_snd.c, tests in match/tests/sd2_snd.py): the
   effect programs and the master volume and pan mode the driver is sent as host commands, the sound memory's block
   map and allocation (the bank tables kept in the library's state), and the clear of the sound memory. */
#ifndef SD2_SND_H
#define SD2_SND_H

#include "sd2_sys.h"

/* a host command of one byte of data: a command word, then the byte (8C12E99C, 8C12E9B0 ...) */
typedef struct {
    Uint32 id;
    Sint8 v;
} SD2_CMD_BYTE;

/* the stop-all command: its word, then six bytes (8C12E9D8) */
typedef struct {
    Uint32 id;
    Uint8 f[6];
} SD2_CMD_STOP;

/* the sound memory's words are written through the AICA's RAM (0xA0800000 and up): the callers hand the pointer
   (plain memory to the C, so no port macro is needed; the copy routine FUN_8c02b450 does the transfer) */
extern Uint8 DAT_8c0da828[];                /* the source of a clear: a zero word, 8C0DA828 */
void FUN_8c02b450(void *src, void *dst, Uint32 size, Uint32 count, Uint32 a, Uint32 b);
SDE_ERR sdPstmStopWrk();                    /* 8C062BC4 (the PCM stream port's stop, its work) */

/* the routines of sd2_snd.c, in address order */
SDE_ERR sdSndClearFxPrg(void);
SDE_ERR sdSndSetFxPrg(Sint8 new_fx_prg_num, Sint8 new_fx_out_num);
SDE_ERR sdSndSetMasterVol(Sint8 vol);
SDE_ERR sdSndSetPanMode(SDE_PAN_MODE pan_mode);
SDE_ERR sdSndStopAll(void);
SDE_ERR sdSndMemClear(Sint32 offset, Sint32 size);
SDE_ERR sdSndMemWriteWord(Uint32 addr, Uint32 value);
SDE_ERR sdSndMemBlockAllocate(SDE_DATA_TYPE bank_type, Sint8 bank_num, Sint32 allocate_ptr, Sint32 allocate_sz);
SDE_ERR sdSndMemAllocateBank(SDE_DATA_TYPE bank_type, Sint8 bank_num, Sint32 allocate_ptr, Sint32 allocate_sz);
SDE_ERR sdSndMemBlockGetMap(const SDE_DATA_TYPE bank_type, const Sint8 bank_num, Sint32 *allocate_ptr, Sint32 *allocate_sz);

#endif

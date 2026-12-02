/* sd_e_mlt.h: the sound library's multi-unit (MLT) download: the mode of a download handle, and sdMltDownloadEx
   (match/src/sd_e_mlt.c, tests in match/tests/sd_e_mlt.py). The state is sd2_sys.h's (sd_state, 8C12E430): the
   download's fields are read by offset (0x464 to 0x484; the segment table at 0x484). */
#ifndef SD_E_MLT_H
#define SD_E_MLT_H

#include "sd2_sys.h"
#include "sd2_snd.h"

/* one segment of an MLT header's table (0x20 bytes each, up to 64): the bank it is, its sound memory block, and
   the download's flag and size. The table is copied into the state (+0x484) as it is. */
typedef struct {
    Sint32 type;            /* +0x00: the bank type (sdSndMemBlockAllocate's bank_type, the download's type) */
    Sint32 num;             /* +0x04: the bank number */
    void *alloc_ptr;        /* +0x08: the sound memory block's address */
    Sint32 alloc_sz;        /* +0x0C: its size; the block is allocated when 0 or more */
    Sint32 dl_flag;         /* +0x10: the segment is downloaded when above 0 (the first one that is becomes current) */
    Sint32 dl_size;         /* +0x14: its size */
    Uint32 unk_18[2];       /* +0x18: not read here */
} MLT_SEG;

/* the routines of sd_e_mlt.c, in address order */
SDE_ERR mlt_set_mode(Uint8 *handle, Sint32 mode);
SDE_ERR mlt_download_ex_work(SDMEMBLK handle);
SDE_ERR sdMltDownloadEx(SDMEMBLK handle);

#endif

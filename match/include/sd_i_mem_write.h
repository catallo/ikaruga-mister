/* sd_i_mem_write.h: the sound library's writes of the sound memory (the AICA's RAM from 0xA0800000) through Sega's G2
   copy FUN_8c02b450 (memory to the AICA: src, dst, the element size, the count and the two step modes). The copy is
   a call here; the port implements it. */
#ifndef SD_I_MEM_WRITE_H
#define SD_I_MEM_WRITE_H

#include "sd_i_mem_read.h"

/* memory to the AICA (8C02B450), the same arguments as FUN_8c02b094 */
void FUN_8c02b450(void *src, void *dst, Sint32 size, Sint32 count, Sint32 src_mode, Sint32 dst_mode);

/* the routines of sd_i_mem_write.c, in address order */
SDE_ERR sdSndMemWrite32(Uint32 addr, Uint32 value);
SDE_ERR sdSndMemWrite8(Uint32 addr, Uint8 value);

#endif

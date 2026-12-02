/* sd_i_mem_read.h: the sound library's reads of the sound memory (the AICA's RAM from 0xA0800000) through Sega's G2 copy
   FUN_8c02b094 (the copy from the AICA to memory, given the source, the destination and the step modes). Used by
   sd_i_mem_write.c, whose byte writer reads the word it changes first. */
#ifndef SD_I_MEM_READ_H
#define SD_I_MEM_READ_H

#include "sd2_sys.h"

/* the G2 copy from the AICA to memory (8C02B094) and from memory to it (8C02B450): src, dst, the element size, the count
   and the two step modes (0: none). The port implements them; here they are calls. */
void FUN_8c02b094(void *src, void *dst, Sint32 size, Sint32 count, Sint32 src_mode, Sint32 dst_mode);

/* the routines of sd_i_mem_read.c, in address order (the two copies of a word read are the game's own; the byte and
   halfword readers use the second) */
SDE_ERR sdSndMemRead32(Uint32 addr, Uint32 *dst);
SDE_ERR sdSndMemRead8(Uint32 addr, Uint8 *dst);
SDE_ERR sdSndMemRead16(Uint32 addr, Uint16 *dst);
SDE_ERR sdSndMemRead32Copy(Uint32 addr, Uint32 *dst);
SDE_ERR sdSndMemRead8Copy(Uint32 addr, Uint8 *dst);

#endif

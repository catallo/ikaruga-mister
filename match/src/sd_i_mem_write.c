/* sd_i_mem_write.c: the sound library's writes to the sound memory (the AICA's RAM from 0xA0800000) through the G2 copy
   FUN_8c02b450. A word write needs its address a multiple of 4 (SDE_ERR_SND_MEM_ADR_ERR otherwise) and writes nothing
   at 0x800000 and up (as signed: negative addresses are written, the address wrapping as the game's copy does). A byte
   write reads the word at addr & ~3 (sdSndMemRead32Copy), changes its byte and writes the word back. */
#include "sd_i_mem_write.h"

/* 8C064254: the word value written to the sound memory at addr (a multiple of 4 below 0x800000); the address error for
   one that is not a multiple of 4. The same as sdSndMemWriteWord (sd2_snd.c, 8C0641FC): the game's own copy */
SDE_ERR sdSndMemWrite32(Uint32 addr, Uint32 value)
{
    SDE_ERR err = 0;
    Uint32 word;

    word = value;
    if ((addr & 3) != 0) {
        err = SDE_ERR_SND_MEM_ADR_ERR;
    } else if ((Sint32)addr < 0x800000) {
        FUN_8c02b450(&word, (Uint8 *)0xA0800000 + addr, 4, 1, 0, 0);
    }
    return err;
}

/* 8C0642AC: the byte value written to the sound memory at addr: the word at addr & ~3 is read, its byte addr & 3 set,
   and the word written back (sdSndMemWrite32). Nothing at 0x800000 and up; returns 0 */
SDE_ERR sdSndMemWrite8(Uint32 addr, Uint8 value)
{
    Uint32 word[2];

    if ((Sint32)addr < 0x800000) {
        sdSndMemRead32Copy(addr & 0xFFFFFFFC, word);
        ((Uint8 *)word)[addr & 3] = value;
        sdSndMemWrite32(addr & 0xFFFFFFFC, word[0]);
    }
    return 0;
}

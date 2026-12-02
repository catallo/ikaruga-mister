/* sd_i_mem_read.c: the sound library's reads of the sound memory's words, bytes and halfwords (the AICA's RAM from
   0xA0800000) through the G2 copy FUN_8c02b094. An address is a byte offset into the sound memory: a word read needs it
   a multiple of 4 (SDE_ERR_SND_MEM_ADR_ERR otherwise), and nothing is read from 0x800000 up (as signed: negative
   addresses are read, the copy's address wrapping as the game's does). The copy writes the word into the destination
   the caller gives in r5 (a pointer, passed through); the byte and halfword readers take the word at addr & ~3 into a
   local buffer and pick their part of it. */
#include "sd_i_mem_read.h"

/* 8C06409C: the sound memory's word at addr into *dst. An address error (SDE_ERR_SND_MEM_ADR_ERR) for an address that
   is not a multiple of 4; nothing is read, and 0 is returned, for one at 0x800000 and up */
SDE_ERR sdSndMemRead32(Uint32 addr, Uint32 *dst)
{
    SDE_ERR err = 0;

    if ((addr & 3) != 0) {
        err = SDE_ERR_SND_MEM_ADR_ERR;
    } else if ((Sint32)addr < 0x800000) {
        FUN_8c02b094((Uint8 *)0xA0800000 + addr, dst, 4, 1, 0, 0);
    }
    return err;
}

/* 8C064170: the same as sdSndMemRead32 (the game has the two copies; this one is the word read the byte and halfword
   readers below call) */
SDE_ERR sdSndMemRead32Copy(Uint32 addr, Uint32 *dst)
{
    SDE_ERR err = 0;

    if ((addr & 3) != 0) {
        err = SDE_ERR_SND_MEM_ADR_ERR;
    } else if ((Sint32)addr < 0x800000) {
        FUN_8c02b094((Uint8 *)0xA0800000 + addr, dst, 4, 1, 0, 0);
    }
    return err;
}

/* 8C0640EC: the sound memory's byte at addr into *dst: the word at addr & ~3 is read (sdSndMemRead32Copy) and its byte
   addr & 3 taken. Nothing is read at 0x800000 and up; returns 0 */
SDE_ERR sdSndMemRead8(Uint32 addr, Uint8 *dst)
{
    Uint32 word[2];

    if ((Sint32)addr < 0x800000) {
        sdSndMemRead32Copy(addr & 0xFFFFFFFC, word);
        *dst = ((Uint8 *)word)[addr & 3];
    }
    return 0;
}

/* 8C0641C0: the same as sdSndMemRead8 (the game has the two copies) */
SDE_ERR sdSndMemRead8Copy(Uint32 addr, Uint8 *dst)
{
    Uint32 word[2];

    if ((Sint32)addr < 0x800000) {
        sdSndMemRead32Copy(addr & 0xFFFFFFFC, word);
        *dst = ((Uint8 *)word)[addr & 3];
    }
    return 0;
}

/* 8C064128: the sound memory's halfword at addr into *dst: the word at addr & ~3 read, and the halfword at addr & 2 of
   it taken (no alignment check: an odd address takes the halfword of its word). Nothing at 0x800000 and up; returns 0 */
SDE_ERR sdSndMemRead16(Uint32 addr, Uint16 *dst)
{
    Uint32 word[2];

    if ((Sint32)addr < 0x800000) {
        sdSndMemRead32Copy(addr & 0xFFFFFFFC, word);
        *dst = *(Uint16 *)((Uint8 *)word + (addr & 2));
    }
    return 0;
}

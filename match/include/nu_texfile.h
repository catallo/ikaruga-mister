/* nu_texfile.h: Njutil's reads of a file for textures (match/src/nu_texfile.c): one GD-ROM file read a block of
   sectors at a time into one buffer, the bytes asked for taken from it. Sega's NuTexture.h (the nuTex* ones) and the
   nuFRead* routines, which that file does not declare. The state they keep is the game's own (Ghidra's names; the
   notes say what each is). */
#ifndef NU_TEXFILE_H
#define NU_TEXFILE_H

#include "sdk.h"

Sint32 nuTexFopen(const char *filename);
void nuTexFclose(void);
void nuTexFseek(Sint32 size, Int type);
Sint32 nuTexFread(void *buf, Sint32 size);
Sint32 nuTexFreadReq(void *buf, Sint32 size);
Sint32 nuTexFreadAll(const char *filename, void *buf, Int size);
Sint32 nuFReadRequestBuffer(Sint32 sector);
Sint32 nuFReadRequest(Sint32 sector, Sint32 size);
void nuFReadStatus(void);
Sint32 nuFReadCheckBuffer(Sint32 sector);

extern GDFS DAT_8c13bab8;           /* the file's handle (0: none) */
extern Sint8 *DAT_8c13babc;         /* the buffer, 32-byte aligned */
extern Sint32 DAT_8c0dab40;         /* the file's size in bytes */
extern Sint32 DAT_8c0dab44;         /* the file's size in sectors */
extern Sint32 DAT_8c0dab38;         /* the sectors in a block (1 when the program starts) */
extern Sint32 DAT_8c0dab48;         /* the position's byte in its sector */
extern Sint32 DAT_8c0dab4c;         /* 1 when the last read was a nuFReadRequest, 0 for a buffer block */
extern Sint32 DAT_8c0dab50;         /* the state: 0 idle, 1 reading, 2 block requested, 3 done, 4 failed */
extern Sint32 DAT_8c0dab54;         /* the sector last asked for */
extern Sint32 DAT_8c0dab58;         /* the position in the file, in bytes */
extern Sint32 DAT_8c0dab5c;         /* the bytes still to read */
extern Sint8 *DAT_8c0dab60;         /* where the next bytes go */
extern Sint32 DAT_8c13bac0;         /* the first sector of the block in the buffer (-1: none) */
extern Sint32 DAT_8c13bac4;         /* the sectors in the buffer */
extern Sint32 DAT_8c13bac8;         /* the bytes in the buffer */
extern Sint32 DAT_8c11ef68;         /* the error: 2 no file, 5 a read failed, 7 the file does not fit */
extern Sint32 DAT_8c11ef6c;         /* gdFsGetStat at the error */
extern Sint32 DAT_8c11ef70;         /* gdFsGetErrStat at the error */

#endif

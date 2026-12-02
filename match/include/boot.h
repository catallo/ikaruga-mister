/* boot.h: scene 1, the boot: the version on the screen, the backup's check, the wait before the attract
   (match/src/boot.c) */
#ifndef BOOT_H
#define BOOT_H

#include "sdk.h"
#include "loader.h"

/* The boot's source file pools its strings at 8C0DDFB4: "%d", the version's lines, "Now,System is
   starting...", then strings of routines the linker left out (AUTO LOAD, SUCCESS, FAILED, a list of names in
   Shift-JIS), then the backup's. A string literal here would go into a block of our own with those missing,
   so the block is named and its strings taken by offset, as title.h does for its file. */
extern char DAT_8c0ddfb4[];
#define BSTR(off) (DAT_8c0ddfb4 + (off))
extern char DAT_8c0dd98c[];         /* "1.002.004", the version */
extern LoadEntry DAT_8c0de194[];       /* bank 2's file table for WARNDAT (bank_load_now) */
extern LoadEntry DAT_8c0de208[];       /* bank 1's file table for COMDAT (bank_load_now_cb) */

typedef struct BootWait {           /* the boot wait's work, 8 bytes */
    Uint8 unk_00;                   /* 0 */
    Uint32 frames;                  /* 18000 (5 minutes) down to 0 */
} BootWait;

typedef struct BootSprite {         /* a sprite of the boot wait's picture */
    Uint32 id;                      /* bank 2's */
    Uint8 alpha;
    Float x, y, z;                  /* a SpritePos without its scale */
} BootSprite;

void boot_wait_draw(BootWait *w);
void boot_wait_update(BootWait *w);
void boot_wait_create(void);
void boot_title_draw(void);
Sint32 mode01_boot(void);

#endif

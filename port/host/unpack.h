/* unpack.h: the game's data from the arcade's GD-ROM (host/unpack.c), and the zip's reader it has (host/unpack_zip.c) */
#ifndef IKA_UNPACK_H
#define IKA_UNPACK_H

#include <stdint.h>

enum { UNPACK_NO_ROM = 12, UNPACK_BAD_ROM = 13, UNPACK_NO_WRITE = 14 };      /* (the game's exit codes for them) */
typedef void (*UNPACK_PROGRESS)(uint32_t done_kb, uint32_t total_kb);
int ika_unpack(const char* rom_dir, const char* main_bin, const char* disc_dir, UNPACK_PROGRESS progress);
int ika_unpack_test(const char* rom_dir, const char* main_bin);        /* test.bin alone, beside main_bin */

typedef struct UNPACK_ZIP UNPACK_ZIP;
UNPACK_ZIP* unpack_zip_open(const char* path);    /* NULL if no zip */
int unpack_zip_has(const UNPACK_ZIP* zip, const char* name, uint32_t size);
uint32_t unpack_zip_crc(const UNPACK_ZIP* zip, const char* name);
int unpack_zip_read(UNPACK_ZIP* zip, const char* name, uint8_t* dst, uint32_t size, void (*step)(uint32_t done));
void unpack_zip_close(UNPACK_ZIP* zip);

#endif

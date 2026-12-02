/* disc.h: files from the disc (match/src/disc.c): the ten directories, a whole file read at once or in the
   background, and the start of the data-set loader that follows it (8C07EA6C on; the same source file in the
   game, by its strings) */
#ifndef DISC_H
#define DISC_H

#include "sdk.h"
#include "model.h"             /* Bank, banks: the data sets dataset_clear empties */

#define DISC_DIRS 10
#define DISC_DIR_ENTRIES 0x100
#define DISC_DIR_BUF_SIZE 0xB040    /* gdFsGetDirrecSize(0x100) */


extern GDFS disc_file;              /* the file being read in the background, or 0 */
extern void *disc_buf;              /* where it is read to */
extern Sint32 disc_size;            /* its size in bytes */
extern Uint8 disc_dir_buf[DISC_DIRS][DISC_DIR_BUF_SIZE];
extern GDFS_DIRREC disc_dirs[DISC_DIRS];

Sint32 disc_read_start(const char *name);
Sint32 disc_read_busy(void);
void *disc_read_end(Sint32 *size);
void disc_read_cancel(void);
void *disc_read(const char *name, Sint32 *size);
Sint32 disc_dirs_load(void);
void disc_dir_set(Uint8 n);
void dataset_clear(Uint8 n);
void disc_init(void);

#endif

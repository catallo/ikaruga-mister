/* disc.c: files from the disc: a whole file read in the background or at once, the ten directories. In the
   game this is the start of the source file of the data-set loader (8C07EA6C on), whose table disc_init clears. */
#include "sdk.h"
#include "disc.h"

Sint32 disc_dir_sizes[DISC_DIRS] = {
    DISC_DIR_ENTRIES, DISC_DIR_ENTRIES, DISC_DIR_ENTRIES, DISC_DIR_ENTRIES, DISC_DIR_ENTRIES,
    DISC_DIR_ENTRIES, DISC_DIR_ENTRIES, DISC_DIR_ENTRIES, DISC_DIR_ENTRIES, DISC_DIR_ENTRIES,
};

char *disc_dir_names[DISC_DIRS] = {
    "ROOT", "SD", "OBJ", "SPR", "STG01", "STG02", "STG03", "STG04", "STG05", "MISC",
};

void *disc_dir_bufs[DISC_DIRS] = {
    disc_dir_buf[0], disc_dir_buf[1], disc_dir_buf[2], disc_dir_buf[3], disc_dir_buf[4],
    disc_dir_buf[5], disc_dir_buf[6], disc_dir_buf[7], disc_dir_buf[8], disc_dir_buf[9],
};

/* 8C07E798: starts reading a whole file of the current directory in the background. 0: started; 1: another
   read is still open; -1: no such file, or no memory */
Sint32 disc_read_start(const char *name)
{
    Sint32 nsct;

    if (disc_file != 0) return 1;
    disc_file = gdFsOpen(name, 0);
    if (disc_file == 0) return -1;
    gdFsGetFileSize(disc_file, &disc_size);
    nsct = (disc_size + 0x7FF) >> 11;
    disc_buf = syMalloc(nsct << 11);
    if (disc_buf == 0) {
        gdFsClose(disc_file);
        disc_file = 0;
        return -1;
    }
    gdFsReqRd32(disc_file, nsct, disc_buf);
    return 0;
}

/* 8C07E830: is the background read still going on? -1 if there is none */
Sint32 disc_read_busy(void)
{
    if (disc_file == 0) return -1;
    return gdFsGetStat(disc_file) == GDD_STAT_READ;
}

/* 8C07E858: the background read is over: closes the file and gives its buffer, which the caller frees */
void *disc_read_end(Sint32 *size)
{
    if (size != 0) *size = disc_size;
    gdFsClose(disc_file);
    disc_file = 0;
    return disc_buf;
}

/* 8C07E890: gives the background read up */
void disc_read_cancel(void)
{
    if (disc_file != 0) {
        gdFsStopRd(disc_file);
        gdFsClose(disc_file);
        syFree(disc_buf);
        disc_file = 0;
    }
}

/* 8C07E8D4: reads a whole file of the current directory, waiting for it; the buffer (whole sectors), or 0 */
void *disc_read(const char *name, Sint32 *size)
{
    GDFS f;
    Sint32 fsize, nsct;
    void *buf;

    f = gdFsOpen(name, 0);
    if (f == 0) return 0;
    gdFsGetFileSize(f, &fsize);
    nsct = (fsize + 0x7FF) >> 11;
    buf = syMalloc(nsct << 11);
    if (buf != 0) {
        gdFsRead(f, nsct, buf);
        if (size != 0) *size = fsize;
    }
    gdFsClose(f);
    return buf;
}

/* 8C07E958: reads the ten directories' records, the root's first; what the last gdFsLoadDir returned (the
   game's compiler kept r0 for it, though disc_init does not look) */
Sint32 disc_dirs_load(void)
{
    Uint8 i;
    Sint32 r;

    disc_dirs[0] = gdFsCreateDirhn(disc_dir_bufs[0], disc_dir_sizes[0]);
    r = gdFsLoadDir("\\", disc_dirs[0]);
    for (i = 1; i < DISC_DIRS; i++) {
        disc_dirs[i] = gdFsCreateDirhn(disc_dir_bufs[i], disc_dir_sizes[i]);
        r = gdFsLoadDir(disc_dir_names[i], disc_dirs[i]);
    }
    return r;
}

/* 8C07E9C8: the directory that files are opened in from now on */
void disc_dir_set(Uint8 n)
{
    gdFsSetDir(disc_dirs[n]);
}

/* 8C07E9E0: empties a data set's entry */
void dataset_clear(Uint8 n)
{
    Uint8 i;

    for (i = 0; i < 32; i++)
        banks[n].name[i] = 0;
    banks[n].state = -1;
    banks[n].models = 0;
    banks[n].nmodels = 0;
    banks[n].sprites = 0;
    banks[n].nsprites = 0;
    banks[n].texlist.textures = 0;
    banks[n].texlist.nbTexture = 0;
}

/* 8C07EA40: once, from game_init */
void disc_init(void)
{
    Uint8 i;

    disc_dirs_load();
    for (i = 0; i < 16; i++)
        dataset_clear(i);
}

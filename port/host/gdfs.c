/* gdfs.c: Sega's GD-ROM file system over a host folder (the disc's files extracted: work/romfs; IKA_DISC names
   another). Whole-file reads, done at once: enough to boot. The directory handles remember a name. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef IKA_DISC_DIR
#define IKA_DISC_DIR "work/romfs"
#endif

typedef struct { char name[16]; } Dir;
typedef struct { FILE *f; int size; } File;
static Dir *cur_dir;

static const char *root(void) { return getenv("IKA_DISC") ? getenv("IKA_DISC") : IKA_DISC_DIR; }

int gdFsMount(void) { return 0; }
int gdFsIsTrayOpen(void) { return 0; }
void *gdFsCreateDirhn(void *buf, int n) { (void)buf; (void)n; return calloc(1, sizeof(Dir)); }
int gdFsLoadDir(const char *name, void *dir)
{
    Dir *d = dir;
    if (name[0] == '\\' || name[0] == '/') name++;
    strncpy(d->name, name, sizeof d->name - 1);
    return 0;
}
int gdFsSetDir(void *dir) { cur_dir = dir; return 0; }

void *gdFsOpen(const char *name, void *key)
{
    char path[1024];
    File *f;
    (void)key;
    snprintf(path, sizeof path, "%s/%s%s%s", root(), cur_dir ? cur_dir->name : "", cur_dir && cur_dir->name[0] ? "/" : "", name);
    f = calloc(1, sizeof *f);
    f->f = fopen(path, "rb");
    if (!f->f) {        /* the disc's names are upper case */
        char *b = strrchr(path, '/');
        for (; b && *b; b++) if (*b >= 'a' && *b <= 'z') *b -= 32;
        f->f = fopen(path, "rb");
    }
    if (!f->f) {
        fprintf(stderr, "gdFsOpen: no %s\n", path);
        free(f);
        return 0;
    }
    fseek(f->f, 0, SEEK_END);
    f->size = (int)ftell(f->f);
    fseek(f->f, 0, SEEK_SET);
    return f;
}
/* gdFsGetFileSize and gdFsGetFileSctSize: the size in bytes, and in 2048-byte sectors (rounded up); TRUE (Bool) */
int gdFsGetFileSize(void *h, int *size) { *size = ((File *)h)->size; return 1; }
int gdFsGetFileSctSize(void *h, int *nsct) { *nsct = (((File *)h)->size + 2047) / 2048; return 1; }
int gdFsReqRd32(void *h, int nsct, void *buf)
{
    File *f = h;
    size_t n = fread(buf, 1, (size_t)nsct * 2048, f->f);
    (void)n;
    return 0;
}
int gdFsRead(void *h, int nsct, void *buf) { return gdFsReqRd32(h, nsct, buf); }
int gdFsGetStat(void *h) { (void)h; return 1; }     /* GDD_STAT_COMPLETE */
void gdFsStopRd(void *h) { (void)h; }
void gdFsClose(void *h) { File *f = h; if (f) { if (f->f) fclose(f->f); free(f); } }

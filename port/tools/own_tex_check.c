/* own_tex_check.c: the port's own textures (port/own/own_tex.c, own_texload.c, own_binary.c) against the decompiled
   libraries' (match/src/nj_texman.c, nj_tex2.c, nj_texfmt.c, nj_texsize.c, nj_texload.c, nj_palette.c, nu_texture.c,
   nu_texreq.c, nu_texbuf.c, nu_texfile.c, nu_binary.c): this file is linked once with each set of objects and makes
   the same calls of each, with a texture memory, a disc and a palette of its own under them; what comes back, the two
   tables, the PowerVR words and the texture memory's bytes are folded into a sum printed line by line, and the two
   outputs must be the same file. port/tools/own_check.sh builds and runs both.

     1. every kind of texture the port's own library keeps, in every size and colour format, right and wrong: loaded
        from a PVM in memory, its words and its bytes in texture memory, released;
     2. 6,000 random loads and releases of lists that share images and palette banks, in tables and a texture memory
        small enough to run out: PVMs in memory, files read whole (nuLoadTexture), files read a piece a call
        (nuLoadTextureReq: the calls it takes are counted) and given up half way (nuLoadTextureReqStop);
     3. the palettes, a palette file, a model file's chunks with their pointers.

   Left out, where the port's own library is meant to differ: a texture with no global index read whole from a file
   (the arcade's library enters it under the index that marks a free image), the small-codebook textures over 64 x 64
   (it reads past its size tables), a file with whole pieces after its texture's end (it fails the load when read
   whole and not when read a piece a call), a list loaded again while loaded. The arcade's variables are in its image
   (work/main.bin, the argument), put where the game has it. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>

typedef uint32_t u32;
typedef struct { void *filename; u32 attr, texaddr; } TEXNAME;
typedef struct { TEXNAME *textures; u32 nbTexture; } TEXLIST;
typedef struct { u32 Type, BitDepth, PixelFormat, nWidth, nHeight, TextureSize, fSurfaceFlags; u32 *pSurface; } SURFACE;
typedef struct { u32 globalIndex; SURFACE s; int count; } TEXSYS;
typedef struct { u32 tsp, tex, bank; TEXSYS *sys; int count; u32 flag; } TEXMNG;
typedef struct { void *palette; uint16_t mode; int16_t bank, offset, count; } TEXPAL;

void njInitTextureEx(TEXMNG *m, int nm, TEXSYS *s, int ns);
int njSetTexture(TEXLIST *l), njSetTextureNum(u32 n), njReleaseTexture(TEXLIST *l);
void njSetTextureName(TEXNAME *t, void *addr, u32 index, u32 attr), njTextureClampMode(int mode);
void njSetPaletteMode(u32 mode), njSetPaletteData(int offset, int count, void *data);
void nuInitTextureBuffer(char *buf, int size);
int nuLoadTexture(TEXLIST *l), nuLoadTextureReq(TEXLIST *l), nuLoadTextureReqStop(void);
int nuLoadTexturePvmMemory(char *pvm, TEXLIST *l), nuLoadPaletteFile(const char *name, TEXPAL *pl);
void *nuReadBinary(char *buf, u32 *pos, u32 *type);

/* the draw state: the port's own library has it as nj_param, the decompiled one as nj_tex_state */
u32 *nj_param;
extern u32 *nj_tex_state __attribute__((weak));
static u32 context[12];

/* the decompiled loader's states, for its table in the image */
extern int (*nu_texreq_tab[10])(void);
int nuLoadTextureReqStart(void) __attribute__((weak)), nuLoadTextureReqFileOpen(void) __attribute__((weak));
int nuLoadTextureReqFileRead(void) __attribute__((weak)), nuLoadTextureReqFileReadWait(void) __attribute__((weak));
int nuLoadTextureReqFileHeader(void) __attribute__((weak)), nuLoadTextureReqMemoryHeader(void) __attribute__((weak));
int nuLoadTextureReqGetSurface(void) __attribute__((weak)), nuLoadTextureReqLoad(void) __attribute__((weak));
int nuLoadTextureReqLoadWaitDma(void) __attribute__((weak));

static u32 seed = 0x2468ACEu, sum = 2166136261u;
static u32 rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static void mix(const void *p, size_t n) { const uint8_t *b = p; while (n--) sum = (sum ^ *b++) * 16777619u; }
static void mixw(u32 w) { mix(&w, 4); }

/* ---- texture memory: host/kamui.c's first fit, 32 bytes at a time ---- */
#define VRAM (8u << 20)
static uint8_t vram[VRAM];
static struct { u32 off, size; } used[4096];
static int nused;
static u32 tex_hi = VRAM;

static int tex_alloc(u32 size, u32 **pp)
{
    u32 lo = 0x1000;
    int i, k;
    size = (size + 31) & ~31u;
    for (i = 0; i <= nused && size != 0; i++) {
        u32 e = i < nused ? used[i].off : tex_hi;
        if (e >= lo && e - lo >= size) {
            for (k = nused; k > i; k--) used[k] = used[k - 1];
            used[i].off = lo, used[i].size = size, nused++;
            *pp = (u32 *)(uintptr_t)lo;
            return 0;
        }
        if (i < nused) lo = used[i].off + used[i].size;
    }
    return 3;
}
static void tex_free(u32 off)
{
    int i;
    for (i = 0; i < nused; i++)
        if (used[i].off == off) { for (; i + 1 < nused; i++) used[i] = used[i + 1]; nused--; return; }
}
static void tex_write(u32 at, const void *src, u32 n) { if (at < VRAM && n <= VRAM - at) memcpy(vram + at, src, n); }

int kmyAllocateArea(u32 flag, u32 size, u32 **pp) { return tex_alloc(size, pp); }
int kmtex_ConfirmSmallVQ(u32 *s, u32 width, u32 **pp, u32 type, u32 **q)
{
    u32 index = s[3] * s[4] / 4;
    if (s[6] & 0x80000000u) index += index / 3 + 16;
    return (int)(0x800 + index);
}
int kmyAllocateSmallVQArea(u32 flag, int size, u32 **pp) { return size <= 0 ? 1 : tex_alloc((u32)size, pp); }
int kmFreeTexture(u32 *s) { tex_free(s[7]); return 0; }
void kmyCopyToTexture(char *dst, const char *src, u32 count, u32 flag) { tex_write((u32)(uintptr_t)dst, src, count); }
void kmyRequestCallback(int n) { }
u32 ika_tex_take(u32 size) { u32 *p; return tex_alloc(size, &p) == 0 ? (u32)(uintptr_t)p : 0xFFFFFFFFu; }
void ika_tex_give(u32 at) { tex_free(at); }
void ika_vram_write(u32 at, const void *src, u32 n) { tex_write(at, src, n); }
static u32 pal_mode;
void kmySetPaletteMode(u32 mode) { pal_mode = mode; }

/* ---- the rest of what the two sets of objects call ---- */
int njLoadTextureFinishDMA(void) { return 1; }
void njReleaseTextureAll(void) { }
int njReLoadTextureLodLN(void *m, char *p, u32 lod) { return 0; }
void syMemCopy(void *d, const void *s, int n) { if (n > 0) memcpy(d, s, (size_t)n); }
void syMemCopy4(void *d, const void *s, int n) { if (n > 0) memcpy(d, s, (size_t)n * 4); }
static uint8_t *heap, *heap_at;
void *syMalloc(u32 n) { void *p = heap_at; heap_at += (n + 31) & ~31u; return p; }
void syFree(void *p) { }

/* ---- the disc: files in memory, read in sectors as host/gdfs.c reads them ---- */
#define NFILE 40
static struct { char name[16]; uint8_t *bytes; u32 size; } disc[NFILE];
static int ndisc;
typedef struct { int file; u32 at; } HANDLE;
static HANDLE handles[65536];
static int nhandles;

void *gdFsOpen(const char *name, void *dir)
{
    int i;
    for (i = 0; i < ndisc; i++)
        if (strcasecmp(name, disc[i].name) == 0 && nhandles < 65536) {
            handles[nhandles].file = i, handles[nhandles].at = 0;
            return &handles[nhandles++];
        }
    return 0;
}
int gdFsGetFileSize(void *h, int *size) { *size = (int)disc[((HANDLE *)h)->file].size; return 1; }
int gdFsGetFileSctSize(void *h, int *n) { *n = (int)((disc[((HANDLE *)h)->file].size + 2047) / 2048); return 1; }
int gdFsReqRd32(void *h, int nsct, void *buf)
{
    HANDLE *f = h;
    u32 n = (u32)nsct * 2048;
    if (n > disc[f->file].size - f->at) n = disc[f->file].size - f->at;
    memcpy(buf, disc[f->file].bytes + f->at, n);
    f->at += n;
    return 0;
}
int gdFsRead(void *h, int nsct, void *buf) { return gdFsReqRd32(h, nsct, buf); }
int gdFsGetStat(void *h) { return 1; }
int gdFsGetErrStat(void *h) { return 0; }
int gdFsGetNumRd(void *h) { return 0; }
int gdFsSeek(void *h, int n, int how) { return 0; }
int gdFsStopRd(void *h) { return 0; }
void gdFsClose(void *h) { }

/* ---- the textures the check makes ---- */
#define NT 5            /* textures a list */
#define NL 6            /* lists */
#define NNAME 20
#define NIMAGE 14
static TEXMNG names[NNAME];
static TEXSYS images[NIMAGE];
static TEXNAME tn[NL][NT];
static char tname[NL][NT][40];
static TEXLIST tl[NL];
static int held[NL];
static u32 tsize[0x13][8][8];       /* a kind and size's bytes, as the first part finds them (0: no such texture) */
static char *pvm;
static char texbuf[2 * 2048];

typedef struct { u32 kind, colour, w, h, index; } TEX;

static void put32(char *p, u32 v) { memcpy(p, &v, 4); }
static void put16(char *p, u32 v) { uint16_t h = (uint16_t)v; memcpy(p, &h, 2); }
static void fill(char *p, u32 n) { while (n--) *p++ = (char)(rnd() >> 4); }

/* a PVM of n textures, numbered in the order given, with `room` bytes each */
static void make_pvm(const TEX *t, int n, u32 flags, const int *number, const u32 *room)
{
    u32 step = (flags & 1 ? 30 : 2) + (flags & 2 ? 2 : 0) + (flags & 4 ? 2 : 0) + (flags & 8 ? 4 : 0) + (flags & 0x400 ? 2 : 0);
    u32 head = (4 + (u32)n * step + 3) & ~3u;
    char *p = pvm;
    int i, k;

    memcpy(p, "PVMH", 4), put32(p + 4, head), put16(p + 8, flags), put16(p + 10, (u32)n);
    memset(p + 12, 0, head);
    for (i = 0, p += 12; i < n; i++, p += step) {
        char *q = p + 2;
        put16(p, (u32)number[i]);
        if (flags & 1) { sprintf(q, "tex%02d_%u", number[i], t[number[i]].index & 0xFF); q += 28; }
        q += (flags & 2 ? 2 : 0) + (flags & 4 ? 2 : 0);
        if (flags & 8) put32(q, t[number[i]].index);
    }
    p = pvm + 8 + head;
    for (k = 0; k < n; k++) {
        memcpy(p, "PVRT", 4), put32(p + 4, 8 + room[k]);
        put32(p + 8, t[k].kind << 8 | t[k].colour), put16(p + 12, t[k].w), put16(p + 14, t[k].h);
        fill(p + 16, room[k]);
        p += 16 + room[k];
    }
    memset(p, 0, 64);
}

/* a file of a texture: a GBIX chunk unless index is all ones, then the PVRT chunk with `room` bytes */
static void make_file(const char *name, const TEX *t, u32 room)
{
    uint8_t *b = malloc(32 + room);
    char *p = (char *)b;

    if (t->index != 0xFFFFFFFFu) { memcpy(p, "GBIX", 4), put32(p + 4, 8), put32(p + 8, t->index), put32(p + 12, 0); p += 16; }
    memcpy(p, "PVRT", 4), put32(p + 4, 8 + room);
    put32(p + 8, t->kind << 8 | t->colour), put16(p + 12, t->w), put16(p + 14, t->h);
    fill(p + 16, room);
    strcpy(disc[ndisc].name, name);
    disc[ndisc].bytes = b, disc[ndisc].size = (u32)(p + 16 + room - (char *)b);
    ndisc++;
}

/* everything the game could see folded into the sum: the lists, the two tables, each loaded texture's words */
static void fold(void)
{
    int l, i;

    for (l = 0; l < NL; l++)
        for (i = 0; i < (int)tl[l].nbTexture && i < NT; i++) {
            TEXNAME *t = &tl[l].textures[i];
            mixw(t->attr);
            if (!(t->attr & 0x200000)) { mixw(t->texaddr); continue; }
            mixw((u32)((TEXMNG *)(uintptr_t)t->texaddr - names));
            njSetTexture(&tl[l]);
            context[2] = rnd() << 8 ^ rnd(), context[3] = rnd();    /* (what the words had before) */
            njSetTextureNum((u32)i);
            njTextureClampMode((int)(rnd() & 3) << 15);
            mix(context + 2, 8);
        }
    for (i = 0; i < NNAME; i++) {
        mix(&names[i], 12);
        mixw(names[i].sys ? (u32)(names[i].sys - images) : 0xFFFFFFFFu);
        mix(&names[i].count, 8);
    }
    for (i = 0; i < NIMAGE; i++)
        if (images[i].globalIndex != 0xFFFFFFFFu) mix(&images[i], sizeof images[i]);
}

int main(int argc, char **argv)
{
    static const u32 kinds[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xB, 0xD, 0x10, 0x11, 0x12 };
    static const u32 sides[] = { 8, 16, 32, 64, 128, 256, 512, 1024, 4, 12, 2048 };
    static const u32 flag_sets[] = { 8, 9, 0xF, 0x10F, 0x408, 0x40F };
    FILE *img;
    uint8_t *ram = mmap((void *)0x8C000000u, 0x1000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    uint8_t *pal = mmap((void *)0xA05F9000u, 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    TEX t[NT], valid[512];
    u32 room[NT];
    int number[NT], nvalid = 0, op, l, i, k, r, tally[5] = { 0 };
    u32 a, b, c, d;

    heap = heap_at = mmap((void *)0x70000000u, 16 << 20, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    pvm = malloc(40u << 20);
    if (argc < 2 || ram == MAP_FAILED || pal == MAP_FAILED || heap == MAP_FAILED || !pvm || (img = fopen(argv[1], "rb")) == NULL
        || fread(ram + 0x20000, 1, 0x100000, img) == 0) {
        fprintf(stderr, "own_tex_check main.bin\n");
        return 1;
    }
    memset(ram + 0x100000, 0, 0x100000);       /* the game's variables start clear */
    nj_param = context;
    if (&nj_tex_state) nj_tex_state = context;
    if (nuLoadTextureReqStart) {
        nu_texreq_tab[1] = nuLoadTextureReqStart, nu_texreq_tab[2] = nuLoadTextureReqFileOpen;
        nu_texreq_tab[3] = nuLoadTextureReqFileRead, nu_texreq_tab[4] = nuLoadTextureReqFileReadWait;
        nu_texreq_tab[5] = nuLoadTextureReqFileHeader, nu_texreq_tab[6] = nuLoadTextureReqMemoryHeader;
        nu_texreq_tab[7] = nuLoadTextureReqGetSurface, nu_texreq_tab[8] = nuLoadTextureReqLoad;
        nu_texreq_tab[9] = nuLoadTextureReqLoadWaitDma;
    }
    for (l = 0; l < NL; l++) {
        tl[l].textures = tn[l];
        for (i = 0; i < NT; i++) tn[l][i].filename = tname[l][i];
    }
    njInitTextureEx(names, NNAME, images, NIMAGE);
    nuInitTextureBuffer(texbuf, sizeof texbuf);

    /* 1. every kind, colour format and size */
    for (a = 0; a < sizeof kinds / sizeof kinds[0]; a++)
        for (b = 0; b < 7; b++)
            for (c = 0; c < sizeof sides / sizeof sides[0]; c++)
                for (d = 0; d < sizeof sides / sizeof sides[0]; d++) {
                    u32 w = sides[c], h = sides[d], span;
                    if (b != 1 && (c > 3 || d > 3) && !(c == 9 && d == 9)) continue;    /* the colours on the small sizes */
                    if ((kinds[a] == 0x10 || kinds[a] == 0x11) && w > 64 && w == h && w <= 1024) continue;
                    t[0].kind = kinds[a], t[0].colour = b, t[0].w = w, t[0].h = h, t[0].index = 0x1000 + (rnd() & 0xFFF);
                    number[0] = 0;
                    span = w * h * 4 + 4096;
                    if (span > (36u << 20)) span = 36u << 20;
                    room[0] = span;
                    make_pvm(t, 1, 8, number, room);
                    tn[0][0].attr = 0, tn[0][0].texaddr = 0;
                    r = nuLoadTexturePvmMemory(pvm, &tl[0]);
                    mixw((u32)r);
                    fold();
                    if (r == 1) {
                        if (span > VRAM - 0x1000) span = VRAM - 0x1000;
                        mix(vram + 0x1000, span);
                        if (b == 1 && c < 8 && d < 8) tsize[kinds[a]][c][d] = images[0].s.TextureSize;
                        if (b == 1 && c < 4 && d < 4 && nvalid < 512) valid[nvalid++] = t[0];
                    }
                    njReleaseTexture(&tl[0]);
                    fold();
                    if (d == sizeof sides / sizeof sides[0] - 1)
                        printf("kind %02X colour %u width %u: %08x\n", kinds[a], b, w, sum);
                }
    printf("%d small textures to draw from\n", nvalid);

    /* 2. lists that share images and banks, in room that runs out */
    tex_hi = 0x1000 + 0xC000;
    for (i = 0; i < NFILE - 1; i++) {      /* the disc: the last name is of no file */
        char name[16];
        TEX f = valid[rnd() % (u32)nvalid];
        u32 cw, ch, bytes;
        for (cw = 0; f.w != 8u << cw; cw++) ;
        for (ch = 0; f.h != 8u << ch; ch++) ;
        bytes = tsize[f.kind][cw][ch] - (f.kind == 2 ? 4 : 0);
        f.index = i % 5 == 4 ? 0xFFFFFFFFu : 100 + rnd() % 10;
        sprintf(name, "F%02d.PVR", i);
        make_file(name, &f, bytes);
    }
    for (op = 0; op < 6000; op++) {
        int how = (int)(rnd() % 8), calls = 0;
        l = (int)(rnd() % NL);
        r = 0;
        if (held[l]) {
            r = njReleaseTexture(&tl[l]);
            held[l] = 0;
            how = 8;
        } else if (how < 3) {              /* a PVM in memory */
            u32 flags = flag_sets[rnd() % 6];
            int n = 1 + (int)(rnd() % NT);
            for (i = 0; i < n; i++) {
                t[i] = valid[rnd() % (u32)nvalid];
                if (rnd() % 40 == 0) t[i].h = t[i].w * 2;           /* (a wrong one now and then) */
                t[i].index = (flags & 0x400 ? (rnd() & 3) << 26 : 0) | (100 + rnd() % 10);
                room[i] = t[i].w * t[i].h * 4 + 4096;
                number[i] = i;
            }
            for (i = n - 1; i > 0; i--) { k = (int)(rnd() % (u32)(i + 1)); a = (u32)number[i], number[i] = number[k], number[k] = (int)a; }
            make_pvm(t, n, flags, number, room);
            for (i = 0; i < NT; i++) {      /* the list's entries may name their own index, and a bank */
                u32 pick = rnd() % 6;
                tn[l][i].attr = pick == 0 ? 0x800000 : pick == 1 ? 0x1000000 : 0;
                tn[l][i].texaddr = pick == 0 ? 100 + rnd() % 10 : pick == 1 ? (rnd() & 3) << 26 | (100 + rnd() % 10) : 0;
            }
            r = nuLoadTexturePvmMemory(pvm, &tl[l]);
            held[l] = 1;
        } else {                            /* files: whole, a piece a call, or given up after some calls */
            int n = 1 + (int)(rnd() % NT), whole = how < 5, stop = how == 7 ? (int)(rnd() % 6) : -1;
            for (i = 0; i < n; i++) {
                int f = (int)(rnd() % NFILE);
                u32 pick = rnd() % 4;
                if (f % 5 == 4 && whole && pick >= 2) pick = 0;     /* (no index at all, read whole: left out) */
                sprintf(tname[l][i], rnd() & 1 ? "F%02d" : rnd() & 1 ? "f%02d.pvr" : "F%02d.PVR", f);
                njSetTextureName(&tn[l][i], tname[l][i], pick == 0 ? 100 + rnd() % 10 : pick == 1 ? (rnd() & 3) << 26 | (100 + rnd() % 10) : 0,
                                 pick == 0 ? 0x800000 : pick == 1 ? 0x1000000 : 0);
            }
            tl[l].nbTexture = (u32)n;
            if (whole) r = nuLoadTexture(&tl[l]);
            else {
                while (calls != stop && (r = nuLoadTextureReq(&tl[l])) == 0) calls++;
                if (calls == stop) r = 100 + nuLoadTextureReqStop();
            }
            held[l] = 1;
        }
        mixw((u32)how), mixw((u32)r), mixw((u32)calls);
        if (how < 8) tally[r == 1 ? 0 : r == -1 ? 1 : 2]++, tally[3] += calls > 0, tally[4] += calls;
        fold();
        if (op % 16 == 15) mix(vram, tex_hi);
        if (op % 500 == 499) printf("%d loads and releases: %08x\n", op + 1, sum);
    }

    printf("%d lists loaded, %d failed part way, %d given up; %d a piece a call, in %d calls that asked for more\n", tally[0], tally[1],
           tally[2], tally[3], tally[4]);

    /* 3. the palettes, a palette file, a model file's chunks */
    for (op = 0; op < 200; op++) {
        static const u32 modes[] = { 0, 1, 2, 3, 6, 7 };
        u32 data[64];
        int from = (int)(rnd() % 960), n = (int)(rnd() % 65);
        fill((char *)data, sizeof data);
        njSetPaletteMode(modes[rnd() % 6]);
        njSetPaletteData(from, n, data);
        mixw(pal_mode);
        mix(pal, 0x1000);
    }
    {
        static uint8_t file[3 * 2048];
        static uint16_t colours[1024];
        TEXPAL pl;
        memset(&pl, 0, sizeof pl);
        pl.palette = colours;
        memcpy(file, "PVPL", 4), put32((char *)file + 4, 8 + 2 * 256);
        put16((char *)file + 8, 0x0102), put16((char *)file + 10, 3), put16((char *)file + 12, 16), put16((char *)file + 14, 256);
        fill((char *)file + 16, 512);
        strcpy(disc[ndisc].name, "COLOURS.PVP"), disc[ndisc].bytes = file, disc[ndisc].size = 16 + 512, ndisc++;
        r = nuLoadPaletteFile("COLOURS.PVP", &pl);
        mixw((u32)r), mix(colours, sizeof colours), mix(&pl.mode, 8);
        r = nuLoadPaletteFile("NONE.PVP", &pl);
        mixw((u32)r);
        file[0] = 'Q';
        r = nuLoadPaletteFile("COLOURS.PVP", &pl);
        mixw((u32)r);
        file[0] = 'P', disc[ndisc - 1].size = 3 * 2048;     /* (more sectors than the buffer has) */
        r = nuLoadPaletteFile("COLOURS.PVP", &pl);
        mixw((u32)r);
        printf("the palettes: %08x\n", sum);
    }
    {
        static const char *tags[] = { "NJCM", "NJTL", "NMDM", "NSSM", "NJBM", "XXXX" };
        static char file[1 << 16];
        u32 pos = 0, type, at = 0;
        for (i = 0; i < 6; i++) {
            u32 words = 16 + rnd() % 200, w, npof = 0, last = 0;
            char *pof;
            memcpy(file + at, tags[i], 4), put32(file + at + 4, words * 4);
            for (w = 0; w < words; w++) put32(file + at + 8 + w * 4, rnd() % 3 ? rnd() % (words * 4) : 0);
            at += 8 + words * 4;
            if (i == 4) continue;       /* (a chunk with no POF0 after it: the next is lost) */
            pof = file + at + 8;
            for (w = 0; w < words; w++) {
                u32 step = w - last;
                if (rnd() % 3) continue;
                if (w == 0 && npof == 0) pof[npof++] = 0x40;
                else if (step < 0x40 && rnd() % 4) pof[npof++] = (char)(0x40 | step);
                else if (rnd() & 1) pof[npof++] = (char)(0x80 | step >> 8), pof[npof++] = (char)step;
                else pof[npof++] = (char)0xC0, pof[npof++] = 0, pof[npof++] = (char)(step >> 8), pof[npof++] = (char)step;
                last = w;
            }
            while (npof & 3) pof[npof++] = 0;
            memcpy(file + at, "POF0", 4), put32(file + at + 4, npof);
            at += 8 + npof;
        }
        for (i = 0; i < 8; i++) {
            char *block = nuReadBinary(file, &pos, &type);
            mixw(type), mixw(pos), mixw((u32)(uintptr_t)block);
            if (block) mix(block, (size_t)(heap_at - (uint8_t *)block));
        }
        printf("a model file's chunks: %08x\n", sum);
    }
    return 0;
}

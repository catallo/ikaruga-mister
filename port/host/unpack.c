/* unpack.c: the game's data made from the arcade's GD-ROM as MAME's set `ikaruga` has it, at the first start: the
   GD-ROM's CHD (gdl-0010.chd) and the DIMM board's PIC (317-5081-jpn.pic, in ikaruga.zip or beside it) give the
   game's image, IKARUGA.BIN, decrypted (DES, the PIC's key): its first megabyte is the program as the board loads
   it (main.bin, host/main.c), and at 0x800000 it holds an ISO 9660 volume with the game's 667 files (romfs/, which
   host/gdfs.c serves). What tools/ikrom.py and tools/romfs.py do on a PC, here in the game, so a player only brings
   the disc's dump.

   The CHD's reading, the PIC's key and the DES are the Capcom vs. SNK 2 port's (gibletto's cvs2-naomi-dc,
   ports/port/naomi/naomi_gd.c, GNU AGPL 3.0; where the key lies in the PIC is as MAME's naomigd.cpp reads it,
   BSD-3-Clause), with libchdr (ext/libchdr, BSD-3-Clause). The zip's reader is its naomi_zip.c (unpack_zip.c). */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../ext/libchdr/include/libchdr/chd.h"
#include "../ext/libchdr/include/libchdr/cdrom.h"

#include "unpack.h"

#define IMAGE "IKARUGA.BIN"
#define IMAGE_SIZE 0x2000000u   /* 32 MB */
#define PROGRAM_SIZE 0x100000u  /* the program as loaded: the image's first megabyte */
#define TEST_AT 0x400000u       /* the test program (the GAME TEST MENU), loaded at the same address: test.bin */
#define VOLUME_AT 0x800000u     /* the game's files: an ISO 9660 volume in the image */
#define CHD_NAME "gdl-0010.chd"
#define ZIP_NAME "ikaruga.zip"
#define PIC_NAME "317-5081-jpn.pic"
#define PIC_SIZE 16384
#define HD_FIRST 45000          /* track 3's first sector: the high-density area, with the ISO 9660 file system */
#define SECTOR 2048
#define KEPT_HUNKS 4

static uint32_t image_size;

static struct {
    FILE* f;
    chd_file* chd;
    uint32_t frame0;            /* the CHD frame of track 3's first sector */
    uint32_t per_hunk, hunk_bytes, data;
    uint8_t* hunks;
    uint32_t hunk_no[KEPT_HUNKS], hunk_used[KEPT_HUNKS], uses;
    uint32_t lba;               /* the image's first sector */
} gd;

/* ---- DES, as the DIMM board decrypts with it ---- */

static uint32_t sp[8][64];
static uint32_t subkey[16][2];

static const uint8_t sbox[8][64] = {
    { 14, 4, 13, 1, 2, 15, 11, 8, 3, 10, 6, 12, 5, 9, 0, 7, 0, 15, 7, 4, 14, 2, 13, 1, 10, 6, 12, 11, 9, 5, 3, 8,
      4, 1, 14, 8, 13, 6, 2, 11, 15, 12, 9, 7, 3, 10, 5, 0, 15, 12, 8, 2, 4, 9, 1, 7, 5, 11, 3, 14, 10, 0, 6, 13 },
    { 15, 1, 8, 14, 6, 11, 3, 4, 9, 7, 2, 13, 12, 0, 5, 10, 3, 13, 4, 7, 15, 2, 8, 14, 12, 0, 1, 10, 6, 9, 11, 5,
      0, 14, 7, 11, 10, 4, 13, 1, 5, 8, 12, 6, 9, 3, 2, 15, 13, 8, 10, 1, 3, 15, 4, 2, 11, 6, 7, 12, 0, 5, 14, 9 },
    { 10, 0, 9, 14, 6, 3, 15, 5, 1, 13, 12, 7, 11, 4, 2, 8, 13, 7, 0, 9, 3, 4, 6, 10, 2, 8, 5, 14, 12, 11, 15, 1,
      13, 6, 4, 9, 8, 15, 3, 0, 11, 1, 2, 12, 5, 10, 14, 7, 1, 10, 13, 0, 6, 9, 8, 7, 4, 15, 14, 3, 11, 5, 2, 12 },
    { 7, 13, 14, 3, 0, 6, 9, 10, 1, 2, 8, 5, 11, 12, 4, 15, 13, 8, 11, 5, 6, 15, 0, 3, 4, 7, 2, 12, 1, 10, 14, 9,
      10, 6, 9, 0, 12, 11, 7, 13, 15, 1, 3, 14, 5, 2, 8, 4, 3, 15, 0, 6, 10, 1, 13, 8, 9, 4, 5, 11, 12, 7, 2, 14 },
    { 2, 12, 4, 1, 7, 10, 11, 6, 8, 5, 3, 15, 13, 0, 14, 9, 14, 11, 2, 12, 4, 7, 13, 1, 5, 0, 15, 10, 3, 9, 8, 6,
      4, 2, 1, 11, 10, 13, 7, 8, 15, 9, 12, 5, 6, 3, 0, 14, 11, 8, 12, 7, 1, 14, 2, 13, 6, 15, 0, 9, 10, 4, 5, 3 },
    { 12, 1, 10, 15, 9, 2, 6, 8, 0, 13, 3, 4, 14, 7, 5, 11, 10, 15, 4, 2, 7, 12, 9, 5, 6, 1, 13, 14, 0, 11, 3, 8,
      9, 14, 15, 5, 2, 8, 12, 3, 7, 0, 4, 10, 1, 13, 11, 6, 4, 3, 2, 12, 9, 5, 15, 10, 11, 14, 1, 7, 6, 0, 8, 13 },
    { 4, 11, 2, 14, 15, 0, 8, 13, 3, 12, 9, 7, 5, 10, 6, 1, 13, 0, 11, 7, 4, 9, 1, 10, 14, 3, 5, 12, 2, 15, 8, 6,
      1, 4, 11, 13, 12, 3, 7, 14, 10, 15, 6, 8, 0, 5, 9, 2, 6, 11, 13, 8, 1, 4, 10, 7, 9, 5, 0, 15, 14, 2, 3, 12 },
    { 13, 2, 8, 4, 6, 15, 11, 1, 10, 9, 3, 14, 5, 0, 12, 7, 1, 15, 13, 8, 10, 3, 7, 4, 12, 5, 6, 11, 0, 14, 9, 2,
      7, 11, 4, 1, 9, 12, 14, 2, 0, 6, 10, 13, 15, 3, 5, 8, 2, 1, 14, 7, 4, 10, 8, 13, 15, 12, 9, 0, 3, 5, 6, 11 },
};

/* the standard's tables count bits from 1, the most significant first */
static const uint8_t perm_p[32] = { 16, 7, 20, 21, 29, 12, 28, 17, 1, 15, 23, 26, 5, 18, 31, 10,
                                    2, 8, 24, 14, 32, 27, 3, 9, 19, 13, 30, 6, 22, 11, 4, 25 };
static const uint8_t pc1[56] = { 57, 49, 41, 33, 25, 17, 9, 1, 58, 50, 42, 34, 26, 18, 10, 2, 59, 51, 43,
                                 35, 27, 19, 11, 3, 60, 52, 44, 36, 63, 55, 47, 39, 31, 23, 15, 7, 62, 54,
                                 46, 38, 30, 22, 14, 6, 61, 53, 45, 37, 29, 21, 13, 5, 28, 20, 12, 4 };
static const uint8_t pc2[48] = { 14, 17, 11, 24, 1, 5, 3, 28, 15, 6, 21, 10, 23, 19, 12, 4,
                                 26, 8, 16, 7, 27, 20, 13, 2, 41, 52, 31, 37, 47, 55, 30, 40,
                                 51, 45, 33, 48, 44, 49, 39, 56, 34, 53, 46, 42, 50, 36, 29, 32 };
static const uint8_t shifts[16] = { 1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1 };
static const uint8_t ip[64] = { 58, 50, 42, 34, 26, 18, 10, 2, 60, 52, 44, 36, 28, 20, 12, 4,
                                62, 54, 46, 38, 30, 22, 14, 6, 64, 56, 48, 40, 32, 24, 16, 8,
                                57, 49, 41, 33, 25, 17, 9, 1, 59, 51, 43, 35, 27, 19, 11, 3,
                                61, 53, 45, 37, 29, 21, 13, 5, 63, 55, 47, 39, 31, 23, 15, 7 };

static uint64_t bit_perm(uint64_t in, int in_bits, const uint8_t* table, int n) {
    uint64_t out = 0;
    int i;
    for (i = 0; i < n; i++) {
        out = out << 1 | (in >> (in_bits - table[i]) & 1);
    }
    return out;
}

/* the initial permutation and its inverse, by table: each byte of the block in turn */
static uint64_t ip_tab[8][256], fp_tab[8][256];

static void des_tables(void) {
    static int made;
    uint8_t fp[64];
    int s, i, b;
    if (made) {
        return;
    }
    made = 1;
    for (s = 0; s < 8; s++) {
        for (i = 0; i < 64; i++) {
            /* the box's row from the outer bits of its six, its column from the inner four */
            uint32_t v = sbox[s][(i & 0x20) | (i & 1) << 4 | (i >> 1 & 0xF)];
            sp[s][i] = (uint32_t)bit_perm((uint64_t)v << (28 - 4 * s), 32, perm_p, 32);
        }
    }
    for (i = 0; i < 64; i++) {
        fp[ip[i] - 1] = (uint8_t)(i + 1);
    }
    for (b = 0; b < 8; b++) {
        for (i = 0; i < 256; i++) {
            uint64_t in = (uint64_t)i << (56 - 8 * b);
            ip_tab[b][i] = bit_perm(in, 64, ip, 64);
            fp_tab[b][i] = bit_perm(in, 64, fp, 64);
        }
    }
}

static void des_key(const uint8_t key[8]) {
    uint64_t k = 0, cd;
    uint32_t c, d;
    int i, j;
    des_tables();
    for (i = 0; i < 8; i++) {
        k = k << 8 | key[i];
    }
    cd = bit_perm(k, 64, pc1, 56);
    c = (uint32_t)(cd >> 28), d = (uint32_t)(cd & 0xFFFFFFF);
    for (i = 0; i < 16; i++) {
        uint64_t sub;
        c = (c << shifts[i] | c >> (28 - shifts[i])) & 0xFFFFFFF;
        d = (d << shifts[i] | d >> (28 - shifts[i])) & 0xFFFFFFF;
        sub = bit_perm((uint64_t)c << 28 | d, 56, pc2, 48);
        /* the 48 bits as eight sixes, two words of four */
        subkey[i][0] = subkey[i][1] = 0;
        for (j = 0; j < 8; j++) {
            subkey[i][j / 4] |= (uint32_t)(sub >> (42 - 6 * j) & 0x3F) << (24 - 8 * (j % 4));
        }
    }
}

static uint64_t by_table(uint64_t x, uint64_t (*tab)[256]) {
    uint64_t out = 0;
    int b;
    for (b = 0; b < 8; b++) {
        out |= tab[b][x >> (56 - 8 * b) & 0xFF];
    }
    return out;
}

/* f(R, K): R expanded to eight sixes, each with its six bits of the key, through the boxes and P */
static uint32_t des_f(uint32_t r, const uint32_t* k) {
    uint32_t rr = r >> 1 | r << 31, out = 0;    /* the expansion's first bit is R's last */
    int j;
    for (j = 0; j < 8; j++) {
        uint32_t six = (j < 7 ? rr >> (26 - 4 * j) : (rr << 2 | rr >> 30)) & 0x3F;
        out |= sp[j][six ^ (k[j / 4] >> (24 - 8 * (j % 4)) & 0x3F)];
    }
    return out;
}

static uint64_t des_decrypt(uint64_t block) {
    uint64_t x = by_table(block, ip_tab);
    uint32_t l = (uint32_t)(x >> 32), r = (uint32_t)x;
    int i;
    for (i = 15; i >= 0; i--) {
        uint32_t t = r;
        r = l ^ des_f(r, subkey[i]);
        l = t;
    }
    return by_table((uint64_t)r << 32 | l, fp_tab);
}

/* the image's bytes as the board has them: each 8-byte block reversed, decrypted and reversed again (the whole
   blocks; a last part of one stays as it is) */
static void decrypt(uint8_t* p, uint32_t n) {
    uint32_t i;
    for (i = 0; i + 8 <= n; i += 8) {
        uint64_t v = 0;
        int b;
        for (b = 7; b >= 0; b--) {
            v = v << 8 | p[i + b];
        }
        v = des_decrypt(v);
        for (b = 0; b < 8; b++) {
            p[i + b] = (uint8_t)(v >> (8 * b));
        }
    }
}

/* ---- the GD-ROM's CHD ---- */

static const uint8_t* chd_hunk(uint32_t h) {
    chd_error err;
    int i, at = 0;
    for (i = 0; i < KEPT_HUNKS; i++) {
        if (gd.hunk_no[i] == h) {
            gd.hunk_used[i] = ++gd.uses;
            return gd.hunks + (size_t)i * gd.hunk_bytes;
        }
        if (gd.hunk_used[i] < gd.hunk_used[at]) {
            at = i;
        }
    }
    gd.hunk_no[at] = ~0u;
    if ((err = chd_read(gd.chd, h, gd.hunks + (size_t)at * gd.hunk_bytes)) != CHDERR_NONE) {
        fprintf(stderr, "unpack: the CHD's hunk %lu not read (%s)\n", (unsigned long)h, chd_error_string(err));
        return NULL;
    }
    gd.hunk_no[at] = h;
    gd.hunk_used[at] = ++gd.uses;
    return gd.hunks + (size_t)at * gd.hunk_bytes;
}

/* n of track 3's sectors from sector lba, 2048 bytes each */
static int read_sectors(uint32_t lba, uint32_t n, uint8_t* out) {
    uint32_t i;
    for (i = 0; i < n; i++) {
        uint32_t frame = gd.frame0 + lba + i - HD_FIRST;
        const uint8_t* hunk = lba + i >= HD_FIRST ? chd_hunk(frame / gd.per_hunk) : NULL;
        if (hunk == NULL) {
            return 0;
        }
        memcpy(out + (size_t)i * SECTOR, hunk + (frame % gd.per_hunk) * CD_FRAME_SIZE + gd.data, SECTOR);
    }
    return 1;
}

static int has_volume(void) {
    uint8_t s[SECTOR];
    return read_sectors(HD_FIRST + 16, 1, s) && memcmp(s + 1, "CD001", 5) == 0;
}

/* track 3's first frame: the tracks before it are each stored padded to 4 frames */
static const char* find_track3(void) {
    char meta[512], type[64], sub[64], pgtype[64], pgsub[64];
    uint32_t phys = 0, i;
    for (i = 0; i < 99; i++) {
        int track = 0, frames = 0, pad = 0, pregap = 0, postgap = 0, n = 0;
        uint32_t len = 0;
        if (chd_get_metadata(gd.chd, GDROM_TRACK_METADATA_TAG, i, meta, sizeof meta - 1, &len, NULL, NULL) ==
            CHDERR_NONE) {
            meta[len] = 0;
            n = sscanf(meta, GDROM_TRACK_METADATA_FORMAT, &track, type, sub, &frames, &pad, &pregap, pgtype, pgsub,
                       &postgap);
        } else if (chd_get_metadata(gd.chd, CDROM_TRACK_METADATA2_TAG, i, meta, sizeof meta - 1, &len, NULL, NULL) ==
                   CHDERR_NONE) {
            meta[len] = 0;
            n = sscanf(meta, CDROM_TRACK_METADATA2_FORMAT, &track, type, sub, &frames, &pregap, pgtype, pgsub, &postgap);
        } else {
            break;
        }
        if (n < 4) {
            break;
        }
        if (track == 3) {
            static const uint32_t gaps[] = { 0, 150 };
            size_t g;
            gd.data = strstr(type, "RAW") != NULL ? 16 : 0;
            for (g = 0; g < sizeof gaps / sizeof gaps[0] + 1; g++) {
                gd.frame0 = phys + (g < sizeof gaps / sizeof gaps[0] ? gaps[g] : (uint32_t)pregap);
                if (has_volume()) {
                    return NULL;
                }
            }
            break;
        }
        phys += ((frames + CD_TRACK_PADDING - 1) / CD_TRACK_PADDING) * CD_TRACK_PADDING;
    }
    return "no ISO 9660 track 3 in the CHD";
}

static uint32_t get32(const uint8_t* p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* the image's place in the file system's root */
static const char* find_image(void) {
    uint8_t pvd[SECTOR];
    uint8_t* dir;
    uint32_t lba, size, o;
    if (!read_sectors(HD_FIRST + 16, 1, pvd)) {
        return "the CHD's volume could not be read";
    }
    lba = get32(pvd + 156 + 2), size = get32(pvd + 156 + 10);
    if (size == 0 || size > (1u << 20) || (dir = malloc(size + SECTOR)) == NULL) {
        return "the CHD's root folder is not readable";
    }
    if (!read_sectors(lba, (size + SECTOR - 1) / SECTOR, dir)) {
        free(dir);
        return "the CHD's root folder could not be read";
    }
    for (o = 0; o < size;) {
        uint32_t n = dir[o], len;
        if (n == 0) {
            o = (o / SECTOR + 1) * SECTOR;      /* records don't cross a sector */
            continue;
        }
        len = dir[o + 32];
        if (!(dir[o + 25] & 2) && len >= sizeof IMAGE - 1 && memcmp(dir + o + 33, IMAGE, sizeof IMAGE - 1) == 0 &&
            (len == sizeof IMAGE - 1 || dir[o + 33 + sizeof IMAGE - 1] == ';')) {
            gd.lba = get32(dir + o + 2);
            image_size = get32(dir + o + 10);
            free(dir);
            return NULL;
        }
        o += n;
    }
    free(dir);
    return "the CHD has no " IMAGE " (is it Ikaruga's GD-ROM, gdl-0010?)";
}

/* the PIC's DES key: seven bytes from every other one at 0x780, and the one at 0x7A0, in reverse */
static int pic_key(const char* dir, uint8_t key[8]) {
    static uint8_t pic[PIC_SIZE];
    char path[1024];
    FILE* f;
    int i, ok = 0;
    snprintf(path, sizeof path, "%s/%s", dir, PIC_NAME);
    if ((f = fopen(path, "rb")) != NULL) {
        ok = fread(pic, 1, PIC_SIZE, f) == PIC_SIZE;
        fclose(f);
    }
    if (!ok) {
        UNPACK_ZIP* z;
        snprintf(path, sizeof path, "%s/%s", dir, ZIP_NAME);
        z = unpack_zip_open(path);
        ok = z != NULL && unpack_zip_has(z, PIC_NAME, PIC_SIZE) && unpack_zip_read(z, PIC_NAME, pic, PIC_SIZE, NULL);
        if (z != NULL) {
            unpack_zip_close(z);
        }
    }
    if (!ok) {
        return 0;
    }
    for (i = 0; i < 7; i++) {
        key[6 - i + 1] = pic[0x780 + 2 * i];
    }
    key[0] = pic[0x7A0];
    return 1;
}

static void gd_close(void) {
    if (gd.chd != NULL) {
        chd_close(gd.chd);          /* (closes the file too) */
    } else if (gd.f != NULL) {
        fclose(gd.f);
    }
    free(gd.hunks);
    memset(&gd, 0, sizeof gd);
}

/* ---- the files written ---- */

/* the folders of a path made, as far as its last slash */
static void make_dirs(char* path) {
    char* p;
    for (p = path + 1; *p != 0; p++) {
        if (*p == '/') {
            *p = 0;
            mkdir(path, 0755);
            *p = '/';
        }
    }
}

static int write_file(const char* path, const uint8_t* data, uint32_t size) {
    FILE* f = fopen(path, "wb");
    int ok;
    if (f == NULL) {
        return 0;
    }
    ok = fwrite(data, 1, size, f) == size;
    return fclose(f) == 0 && ok;
}

typedef struct {
    const uint8_t* image;
    uint32_t lba0;              /* the volume's sector numbers start here (a GD-ROM's: 45000) */
    const char* out;            /* romfs's folder */
    uint32_t files, bytes;
    uint32_t done_kb, total_kb;
    UNPACK_PROGRESS progress;
    int failed;
} WALK;

/* the bytes of the volume's sector lba, or NULL past the image */
static const uint8_t* vol(const WALK* w, uint32_t lba, uint32_t size) {
    uint64_t at = (uint64_t)VOLUME_AT + (uint64_t)(lba - w->lba0) * SECTOR;
    return lba >= w->lba0 && at + size <= IMAGE_SIZE ? w->image + at : NULL;
}

/* a folder's files written, and its folders' in turn */
static void walk(WALK* w, uint32_t lba, uint32_t size, const char* path, int depth) {
    const uint8_t* dir = vol(w, lba, size);
    uint32_t o;
    if (dir == NULL || depth > 8) {
        w->failed = 1;
        return;
    }
    for (o = 0; o < size && !w->failed;) {
        uint32_t n = dir[o], len, flba, fsize, k;
        char name[64], full[1280];
        if (n == 0) {
            o = (o / SECTOR + 1) * SECTOR;
            continue;
        }
        len = dir[o + 32], flba = get32(dir + o + 2), fsize = get32(dir + o + 10);
        if (len == 1 && dir[o + 33] <= 1) {     /* the folder itself, and the one above */
            o += n;
            continue;
        }
        for (k = 0; k < len && k + 1 < sizeof name && dir[o + 33 + k] != ';'; k++) {
            name[k] = (char)dir[o + 33 + k];
        }
        name[k] = 0;
        snprintf(full, sizeof full, "%s/%s%s", w->out, path, name);
        if (dir[o + 25] & 2) {
            char sub[512];
            snprintf(sub, sizeof sub, "%s%s/", path, name);
            walk(w, flba, fsize, sub, depth + 1);
        } else {
            const uint8_t* data = vol(w, flba, fsize);
            make_dirs(full);
            if (data == NULL || !write_file(full, data, fsize)) {
                fprintf(stderr, "unpack: %s could not be written (%s)\n", full, data == NULL ? "outside the image" : strerror(errno));
                w->failed = 1;
                return;
            }
            w->files++, w->bytes += fsize;
            w->done_kb += fsize >> 10;
            if (w->progress != NULL) {
                w->progress(w->done_kb < w->total_kb ? w->done_kb : w->total_kb - 1, w->total_kb);
            }
        }
        o += n;
    }
}

/* the volume's files into out; their count, or 0 */
static uint32_t write_volume(const uint8_t* image, const char* out, uint32_t done_kb, uint32_t total_kb, UNPACK_PROGRESS progress) {
    const uint8_t* pvd = image + VOLUME_AT + 16 * SECTOR;
    WALK w;
    uint32_t rlba, rsize, s;
    if (memcmp(pvd + 1, "CD001", 5) != 0) {
        fprintf(stderr, "unpack: no file system in the image at %#x\n", VOLUME_AT);
        return 0;
    }
    rlba = get32(pvd + 156 + 2), rsize = get32(pvd + 156 + 10);
    memset(&w, 0, sizeof w);
    w.image = image, w.out = out, w.done_kb = done_kb, w.total_kb = total_kb, w.progress = progress;
    /* the volume's sector numbers are a GD-ROM's (its first is 45000), not from 0: the root folder's own record,
       in the sector it is in, says which (tools/romfs.py) */
    for (s = 17; s < 4096; s++) {
        const uint8_t* p = image + VOLUME_AT + s * SECTOR;
        if (p[0] == 0x22 && get32(p + 2) == rlba) {
            break;
        }
    }
    if (s == 4096) {
        fprintf(stderr, "unpack: the image's root folder was not found\n");
        return 0;
    }
    w.lba0 = rlba - s;
    walk(&w, rlba, rsize, "", 0);
    if (w.failed) {
        return 0;
    }
    fprintf(stderr, "unpack: %u files, %u bytes, in %s\n", (unsigned)w.files, (unsigned)w.bytes, out);
    return w.files;
}

static int unpack(const char* rom_dir, const char* main_bin, const char* disc_dir, UNPACK_PROGRESS progress, int only_test);

/* The game's data from the GD-ROM's dump in rom_dir: main.bin written as main_bin, the files below disc_dir. main.bin
   is written last, under another name until it is whole: a start that finds it finds all the data. 0 when done;
   UNPACK_NO_ROM when the dump is not there, UNPACK_BAD_ROM when it cannot be read as Ikaruga's, UNPACK_NO_WRITE when
   the data cannot be written. progress(done, total), in KB, as it goes (NULL: none) */
int ika_unpack(const char* rom_dir, const char* main_bin, const char* disc_dir, UNPACK_PROGRESS progress) {
    return unpack(rom_dir, main_bin, disc_dir, progress, 0);
}

/* only the test program (test.bin beside main_bin): for data unpacked before the test program was */
int ika_unpack_test(const char* rom_dir, const char* main_bin) {
    return unpack(rom_dir, main_bin, "", NULL, 1);
}

static int unpack(const char* rom_dir, const char* main_bin, const char* disc_dir, UNPACK_PROGRESS progress, int only_test) {
    char path[1024], tmp[1100];
    uint8_t key[8];
    uint8_t* image = NULL;
    const chd_header* h;
    const char* why;
    uint32_t i, total_kb, done_kb = 0;
    int code = UNPACK_BAD_ROM;
    snprintf(path, sizeof path, "%s/%s", rom_dir, CHD_NAME);
    if ((gd.f = fopen(path, "rb")) == NULL) {
        fprintf(stderr, "unpack: no %s (%s)\n", path, strerror(errno));
        return UNPACK_NO_ROM;
    }
    if (!pic_key(rom_dir, key)) {
        fprintf(stderr, "unpack: no %s in %s, as a file or in %s\n", PIC_NAME, rom_dir, ZIP_NAME);
        gd_close();
        return UNPACK_NO_ROM;
    }
    des_key(key);
    if (chd_open_file(gd.f, CHD_OPEN_READ, NULL, &gd.chd) != CHDERR_NONE) {
        fprintf(stderr, "unpack: %s could not be opened as a CHD\n", path);
        gd_close();
        return UNPACK_BAD_ROM;
    }
    h = chd_get_header(gd.chd);
    gd.hunk_bytes = h->hunkbytes;
    gd.per_hunk = h->hunkbytes / CD_FRAME_SIZE;
    memset(gd.hunk_no, 0xFF, sizeof gd.hunk_no);
    if (h->unitbytes != CD_FRAME_SIZE || gd.per_hunk == 0 || (gd.hunks = malloc((size_t)KEPT_HUNKS * h->hunkbytes)) == NULL) {
        fprintf(stderr, "unpack: %s is not a GD-ROM's CHD\n", path);
        gd_close();
        return UNPACK_BAD_ROM;
    }
    if ((why = find_track3()) != NULL || (why = find_image()) != NULL) {
        fprintf(stderr, "unpack: %s: %s\n", path, why);
        gd_close();
        return UNPACK_BAD_ROM;
    }
    if (image_size != IMAGE_SIZE || (image = malloc(IMAGE_SIZE)) == NULL) {
        fprintf(stderr, "unpack: %s: %s is %u bytes, not %u\n", path, IMAGE, (unsigned)image_size, (unsigned)IMAGE_SIZE);
        gd_close();
        return UNPACK_BAD_ROM;
    }
    /* the steps, in KB of the image: read and decrypted (its 32 MB), then the files written (about 19 MB) */
    total_kb = (IMAGE_SIZE >> 10) + (20u << 10);
    fprintf(stderr, "unpack: %s at sector %u of %s, %u bytes\n", IMAGE, (unsigned)gd.lba, path, (unsigned)image_size);
    for (i = 0; i < IMAGE_SIZE; i += 0x40000) {
        if (!read_sectors(gd.lba + i / SECTOR, 0x40000 / SECTOR, image + i)) {
            fprintf(stderr, "unpack: %s could not be read at %#x\n", path, (unsigned)i);
            goto out;
        }
        decrypt(image + i, 0x40000);
        done_kb += 0x40000 >> 10;
        if (progress != NULL) {
            progress(done_kb, total_kb);
        }
    }
    if (memcmp(image, "NAOMI", 5) != 0 || memcmp(image + VOLUME_AT + 16 * SECTOR + 1, "CD001", 5) != 0) {
        fprintf(stderr, "unpack: the image does not decrypt to a NAOMI game's (the PIC is not this disc's?)\n");
        goto out;
    }
    code = UNPACK_NO_WRITE;
    snprintf(tmp, sizeof tmp, "%s/", disc_dir);
    make_dirs(tmp);
    if (!only_test && write_volume(image, disc_dir, done_kb, total_kb, progress) == 0) {
        goto out;
    }
    {   /* the test program beside the game's (test.bin), before main.bin: a start that finds main.bin finds both */
        char test[1100];
        const char* slash = strrchr(main_bin, '/');
        snprintf(test, sizeof test, "%.*stest.bin", slash != NULL ? (int)(slash - main_bin + 1) : 0, main_bin);
        make_dirs(test);
        if (!write_file(test, image + TEST_AT, PROGRAM_SIZE)) {
            fprintf(stderr, "unpack: %s could not be written (%s)\n", test, strerror(errno));
            goto out;
        }
    }
    if (only_test) {
        fprintf(stderr, "unpack: the test program written beside %s\n", main_bin);
        code = 0;
        goto out;
    }
    snprintf(tmp, sizeof tmp, "%s.new", main_bin);
    make_dirs(tmp);
    if (!write_file(tmp, image, PROGRAM_SIZE) || rename(tmp, main_bin) != 0) {
        fprintf(stderr, "unpack: %s could not be written (%s)\n", main_bin, strerror(errno));
        goto out;
    }
    if (progress != NULL) {
        progress(total_kb, total_kb);
    }
    fprintf(stderr, "unpack: %s written: the game's data is whole\n", main_bin);
    code = 0;
out:
    free(image);
    gd_close();
    return code;
}

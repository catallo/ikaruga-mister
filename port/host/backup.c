/* backup.c: the NAOMI's backup SRAM (32 KB at 0x00200000, seen by the game at 0xA0200000), kept in a file, and the
   routines of Sega's NAOMI library that keep the game's backup in it (8C070768-8C070D24, the callees of nlaInitUserBackup
   8C0731E8 and nlaUpdateUserBackup 8C073206), as the arcade's own code does them.

   Layout (from that code):
     0x000-0x0F7  the library's system area (credit settings), two copies at 0x008 and 0x100: crc16 and flags at +0/+4,
                  0xF0 bytes of data from +8; checked by FUN_8c070930 (the credits' set-up, nla*, not here)
     0x1F8, 0x208 the user backup's two headers: crc16, size, size rounded up to 4, 0
     0x218        the user backup's copy A (the rounded size), then copy B straight after
   A blank SRAM (zeros) has no valid check anywhere, so the library takes the defaults route by itself: nlaInitUserBackup
   returns 3 (boot.c then calls backup_default(), the game's own defaults) and writes both copies; the system area's
   defaults are the credits' set-up's. Nothing is invented here.

   The file: backup.bin, the SRAM as it is (32 KB), beside the program's data (the folder of IKA_MAIN_BIN, or
   IKA_SAVE_DIR); written by a thread when the SRAM has changed, at most every 2 s, or on the MiSTer when its OSD is
   opened (IKA_SAVE_MODE below), and at exit. IKA_SAVE=0: no file, a blank SRAM each run.
   The NAOMI's EEPROM (the BIOS's own settings and the game's, through the JVS boards' bus) is not read by this game's
   code (no access in the program image: no 0xA05F74xx EEPROM routine, no nlaInitUserEEPROM), so there is no eeprom.bin.

   The routines are weak: when match/src has them decompiled, those are used. */
#define _GNU_SOURCE
#include <errno.h>
#include <libgen.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include "host.h"

#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
#ifndef IKA_MAIN_BIN
#define IKA_MAIN_BIN "../work/main.bin"
#endif

#define SRAM_AT   0xA0200000u
#define SRAM_SIZE 0x8000u
#define W(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define SRAM ((uint8_t *)(uintptr_t)SRAM_AT)

/* the library's variables (8C13BAEC-8C13BB2C) */
#define V_SYS_STATE 0x8C13BAECu
#define V_SYS_OWN   0x8C13BAF0u     /* uint32 *: 0xA0200008 */
#define V_SYS_A     0x8C13BAF4u
#define V_SYS_B     0x8C13BAF8u
#define V_SYS_BASE  0x8C13BAFCu
#define V_UB_OK     0x8C13BB00u
#define V_UB_HA     0x8C13BB04u     /* header A: crc, size, rounded, 0 */
#define V_UB_HB     0x8C13BB14u
#define V_UB_BUF    0x8C13BB24u     /* the game's buffer */
#define V_UB_SIZE   0x8C13BB28u
#define V_UB_RSIZE  0x8C13BB2Cu

static char save_path[512];
static uint8_t saved[SRAM_SIZE];
static int save_on;

/* the file written from a copy of the SRAM; the copy is what is then known to be on disk */
static void sram_write_file(const uint8_t *copy)
{
    char tmp[sizeof save_path + 8];
    FILE *f;
    int whole;
    snprintf(tmp, sizeof tmp, "%s.tmp", save_path);
    f = fopen(tmp, "wb");
    if (!f) { fprintf(stderr, "ika: %s: %s\n", tmp, strerror(errno)); return; }
    whole = fwrite(copy, 1, SRAM_SIZE, f) == SRAM_SIZE;
    if (!(fclose(f) == 0 && whole && rename(tmp, save_path) == 0)) remove(tmp);
}

/* the writes on a thread of their own: the MiSTer's SD card is mounted sync, and a save there (a file made, written,
   renamed) held the game's thread for about 65 ms; the game changes its SRAM every couple of seconds on the title
   (its clocks), so that was a dropped run of frames each time. The frame's check copies the SRAM when it changed (at
   most every 2 s) and hands the copy over; at exit the SRAM is written on the spot. */
#include <pthread.h>
static pthread_mutex_t save_mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t save_cv = PTHREAD_COND_INITIALIZER;
static uint8_t save_copy[SRAM_SIZE];
static int save_pending, save_thread_up;
static void *save_thread(void *arg)
{
    static uint8_t mine[SRAM_SIZE];
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&save_mx);
        while (!save_pending) pthread_cond_wait(&save_cv, &save_mx);
        memcpy(mine, save_copy, SRAM_SIZE);
        save_pending = 0;
        sram_write_file(mine);              /* under the lock: the exit's write waits for this one */
        pthread_mutex_unlock(&save_mx);
    }
    return 0;
}

/* IKA_SAVE_MODE: when the file is written while the game runs (it is always written at exit)
     auto  when the SRAM has changed, at most every 2 s (the default)
     osd   when the MiSTer's OSD is opened, as an FPGA core writes its NVRAM then: the SD card is not written as the
           game plays. A power cut loses what changed since the OSD was last opened.
     scene when the scene changes (the title, a stage, the ranking: g_mode_prev) and the SRAM has changed: the
           MiSTer's launcher's default. A score is on the card once the game has left the ranking, whether or not
           the MiSTer is then switched off without leaving the game; while a stage plays nothing is compared or
           written (the frame's check is the scene's number alone: the game's clocks change the SRAM every couple
           of seconds, and auto writes the card as often, all through play)
     exit  only as the game ends (the quit, the OSD's Reset game, another core loaded; nothing is looked at or
           written while the game runs). Switching the MiSTer off without leaving the game loses what changed
           since it started.
     off   never (not at exit either): the file is read at the start and left as it is
   The OSD's opens come from the wrapper's page (mister_input.c); without it there are none, and only the exit saves */
__attribute__((weak)) unsigned ika_osd_opens(void) { return 0; }
static int save_mode = -1;                  /* 0 auto, 1 osd, 2 off, 3 exit, 4 scene */

/* each frame from njWaitVBlank: the SRAM handed to the writer if it changed (and, in osd mode, the OSD opened) */
void ika_backup_sync(void)
{
    static struct timespec last;
    static unsigned opens_seen;
    struct timespec now;
    if (save_mode < 0) {
        const char *m = getenv("IKA_SAVE_MODE");
        save_mode = m && !strcmp(m, "osd") ? 1 : m && !strcmp(m, "off") ? 2 : m && !strcmp(m, "exit") ? 3 :
                    m && !strcmp(m, "scene") ? 4 : 0;
        opens_seen = ika_osd_opens();
        if (save_on && save_mode == 2) fprintf(stderr, "ika: saves off: %s read, never written\n", save_path);
        else if (save_on && save_mode == 3) fprintf(stderr, "ika: saves (%s) written as the game ends\n", save_path);
        else if (save_on && save_mode == 4) fprintf(stderr, "ika: saves (%s) written when the scene changes, and at exit\n", save_path);
        else if (save_on) fprintf(stderr, "ika: saves (%s) written %s, and at exit\n", save_path,
                                  save_mode ? "when the OSD is opened" : "when changed, at most every 2 s");
    }
    if (save_mode == 2 || save_mode == 3) return;
    if (save_mode == 4) {
        static uint32_t scene = 0xFFFFFFFFu;
        uint32_t is = W(0x8C174E24);                        /* g_mode_prev: the scene that last started */
        if (is == scene) return;
        scene = is;
        if (!save_on || memcmp(saved, SRAM, SRAM_SIZE) == 0) return;
    } else if (save_mode) {
        unsigned o = ika_osd_opens();
        if (o == opens_seen) return;
        opens_seen = o;
        if (!save_on || memcmp(saved, SRAM, SRAM_SIZE) == 0) return;
        fprintf(stderr, "ika: the OSD opened: the backup SRAM saved\n");
    } else if (!save_on || memcmp(saved, SRAM, SRAM_SIZE) == 0) return;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (!save_mode && last.tv_sec && (now.tv_sec - last.tv_sec) * 1000 + (now.tv_nsec - last.tv_nsec) / 1000000 < 2000) return;
    if (!save_thread_up) {
        pthread_t t;
        save_thread_up = pthread_create(&t, 0, save_thread, 0) == 0 ? 1 : -1;
        if (save_thread_up > 0) pthread_detach(t);
    }
    if (save_thread_up < 0) { sram_write_file(SRAM); memcpy(saved, SRAM, SRAM_SIZE); last = now; return; }
    if (pthread_mutex_trylock(&save_mx) != 0) {             /* a write still going: the next frame */
        if (save_mode == 1) opens_seen--;                   /* (the open taken again then) */
        return;
    }
    memcpy(save_copy, SRAM, SRAM_SIZE);
    memcpy(saved, SRAM, SRAM_SIZE);
    save_pending = 1;
    pthread_cond_signal(&save_cv);
    pthread_mutex_unlock(&save_mx);
    last = now;
}

/* at exit: the SRAM as it is now, written here (after any write the thread has under way). Also called by the MiSTer's
   front end as a stop is asked for and first thing at its exit (mister_front.c): its own exit closes Pinedra's GL,
   which does not come back when another core was loaded (the driver ends the program 3 s later), and this ran after
   it, so a change of core lost the save */
void ika_backup_final(void)
{
    static int told;
    if (!save_on || save_mode == 2) return;
    pthread_mutex_lock(&save_mx);
    if (memcmp(saved, SRAM, SRAM_SIZE) == 0) {
        pthread_mutex_unlock(&save_mx);
        if (!told++) fprintf(stderr, "ika: saves: the backup SRAM as it was last written (or read): nothing to write\n");
        return;
    }
    memcpy(saved, SRAM, SRAM_SIZE);
    sram_write_file(saved);
    pthread_mutex_unlock(&save_mx);
    told = 1;
    fprintf(stderr, "ika: saves: the backup SRAM written as the game ends\n");
}

/* maps the SRAM and loads its file: 0 ok */
int ika_backup_map(void)
{
    const char *dir = getenv("IKA_SAVE_DIR"), *off = getenv("IKA_SAVE");
    void *p = mmap((void *)SRAM_AT, SRAM_SIZE, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    FILE *f;
    if (p != (void *)SRAM_AT) { fprintf(stderr, "ika: SRAM mapping failed: %s\n", strerror(errno)); return -1; }
    save_on = !(off && off[0] == '0');
    if (!save_on) { memcpy(saved, SRAM, SRAM_SIZE); return 0; }
    if (dir) snprintf(save_path, sizeof save_path, "%s/backup.bin", dir);
    else {
        char bin[512];
        snprintf(bin, sizeof bin, "%s", getenv("IKA_MAIN_BIN") ? getenv("IKA_MAIN_BIN") : IKA_MAIN_BIN);
        snprintf(save_path, sizeof save_path, "%s/backup.bin", dirname(bin));
    }
    f = fopen(save_path, "rb");
    if (f) {
        size_t n = fread(SRAM, 1, SRAM_SIZE, f);
        fclose(f);
        fprintf(stderr, "ika: backup SRAM from %s (%zu bytes)\n", save_path, n);
    } else fprintf(stderr, "ika: no %s: a blank backup SRAM (the game makes its defaults)\n", save_path);
    memcpy(saved, SRAM, SRAM_SIZE);
    atexit(ika_backup_final);
    return 0;
}

#ifndef IKA_OWN     /* (the port's own board has the backup memory's records its own way: own/own_board.c) */
/* 8C070768: the check: bytes from p, n of them. r starts as 0xDEBDEB00; for each byte its low byte is replaced by the
   byte, then 8 times: doubled, with 0x10210000 added when the top bit was set; 8 more; the top 16 bits */
#define WEAK __attribute__((weak))
WEAK uint32_t FUN_8c070768(const uint8_t *p, uint32_t n)
{
    uint32_t r = 0xDEBDEB00u, i, k;
    for (i = 0; i < n; i++) {
        r = (r & 0xFFFFFF00u) + p[i];
        for (k = 0; k < 8; k++) r = r >= 0x80000000u ? r + r + 0x10210000u : r + r;
    }
    for (k = 0; k < 8; k++) r = r >= 0x80000000u ? r + r + 0x10210000u : r + r;
    return r >> 16;
}

/* 8C070A40: the two headers read from the SRAM; 8C070A6E, 8C070A86: written back */
WEAK void FUN_8c070a40(void)
{
    memcpy((void *)(uintptr_t)V_UB_HA, SRAM + 0x1F8, 16);
    memcpy((void *)(uintptr_t)V_UB_HB, SRAM + 0x208, 16);
}
WEAK void FUN_8c070a6e(void) { memcpy(SRAM + 0x1F8, (void *)(uintptr_t)V_UB_HA, 16); }
WEAK void FUN_8c070a86(void) { memcpy(SRAM + 0x208, (void *)(uintptr_t)V_UB_HB, 16); }
/* 8C070A9E, 8C070ABC: the game's buffer (rounded size) written to copy A, copy B */
WEAK void FUN_8c070a9e(void) { memcpy(SRAM + 0x218, (void *)(uintptr_t)W(V_UB_BUF), W(V_UB_RSIZE) & ~3u); }
WEAK void FUN_8c070abc(void) { memcpy(SRAM + 0x218 + W(V_UB_RSIZE), (void *)(uintptr_t)W(V_UB_BUF), W(V_UB_RSIZE) & ~3u); }
/* 8C070BB2, 8C070BC8: copy A, copy B read into a buffer (n bytes, in words) */
WEAK void FUN_8c070bb2(uint32_t n, void *buf) { memcpy(buf, SRAM + 0x218, n & ~3u); }
WEAK void FUN_8c070bc8(uint32_t n, void *buf) { memcpy(buf, SRAM + 0x218 + n, n & ~3u); }
/* 8C070A2E: a buffer zeroed */
WEAK void FUN_8c070a2e(int n, uint8_t *buf) { while (n-- > 0) *buf++ = 0; }

/* 8C070B20 (nlaUpdateUserBackup's body): the game's buffer checked, both headers and copies written */
WEAK void FUN_8c070b20(void)
{
    uint32_t crc = FUN_8c070768((const uint8_t *)(uintptr_t)W(V_UB_BUF), W(V_UB_RSIZE)) & 0xFFFF;
    W(V_UB_HA) = crc;
    W(V_UB_HA + 4) = W(V_UB_SIZE);
    W(V_UB_HA + 8) = W(V_UB_RSIZE);
    W(V_UB_HA + 12) = 0;
    W(V_UB_HB + 4) = W(V_UB_SIZE);
    W(V_UB_HB + 8) = W(V_UB_RSIZE);
    W(V_UB_HB + 12) = 0;
    W(V_UB_HB) = crc;
    FUN_8c070a6e();
    FUN_8c070a9e();
    FUN_8c070a86();
    FUN_8c070abc();
}

/* 8C070C0E (nlaInitUserBackup's body): the backup of size bytes into buf, from whichever copy is whole: 0 both
   whole, 1 B was not (A rewritten to both), 2 A was not (B rewritten to both), 3 neither (zeros, written: the
   caller makes the defaults and saves), -1 a size that cannot be kept */
WEAK int FUN_8c070c0e(uint32_t size, void *buf)
{
    uint32_t rsize = size, ha, hb, c;
    int r;
    if (size & 3) rsize = ((size >> 2) + 1) * 4;
    if (rsize * 2 + 0x218 > 0x8000 || size == 0) { W(V_UB_OK) = 0; return -1; }
    W(V_UB_OK) = 1;
    W(V_UB_BUF) = (uint32_t)(uintptr_t)buf;
    W(V_UB_SIZE) = size;
    W(V_UB_RSIZE) = rsize;
    FUN_8c070a40();
    ha = W(V_UB_HA) & 0xFFFF;
    hb = W(V_UB_HB) & 0xFFFF;
    if (W(V_UB_HA + 4) == size && W(V_UB_HB + 4) == size && W(V_UB_HA + 8) == rsize && W(V_UB_HB + 8) == rsize) {
        FUN_8c070bb2(rsize, buf);
        c = FUN_8c070768(buf, rsize) & 0xFFFF;
        if (c == ha) {
            FUN_8c070bc8(rsize, buf);
            c = FUN_8c070768(buf, rsize) & 0xFFFF;
            r = c == hb ? 0 : 1;
        } else {
            FUN_8c070bc8(rsize, buf);
            c = FUN_8c070768(buf, rsize) & 0xFFFF;
            r = c == hb ? 2 : 3;
        }
    } else r = 3;
    if (r == 1) FUN_8c070bb2(rsize, buf);
    else if (r == 2) FUN_8c070bc8(rsize, buf);
    else if (r == 3) FUN_8c070a2e((int)rsize, buf);
    if (r != 0) FUN_8c070b20();
    return r;
}

/* 8C0731E8 nlaInitUserBackup, 8C073206 nlaUpdateUserBackup: the Maple-bus wait they start with (0xA05F7418: zero here)
   then the bodies above. Weak until their decompilation (match/src/nla_*.c) is in */
WEAK int FUN_8c0731e8(int size, void *sdram) { return FUN_8c070c0e((uint32_t)size, sdram); }
WEAK void FUN_8c073206(void) { FUN_8c070b20(); }

/* 8C070930, with 8C0707BE-8C0708F4: the system area's check (3 and zeroed when neither copy is whole, 0 whole, 1 and 2
   repaired from the other) */
static uint32_t *sysA(void) { return (uint32_t *)(uintptr_t)W(V_SYS_A); }
static uint32_t *sysB(void) { return (uint32_t *)(uintptr_t)W(V_SYS_B); }
static void sys_copy(const uint32_t *from, uint32_t *to)
{
    memcpy(to + 2, from + 2, 0xE0);
    *to = *from;
}
WEAK uint32_t FUN_8c070930(void)
{
    uint32_t b0 = W(SRAM_AT + 0x100), a0 = W(SRAM_AT + 8), ca, cb, r;
    W(V_SYS_STATE) = 0;
    W(V_SYS_BASE) = SRAM_AT;
    W(V_SYS_OWN) = SRAM_AT + 8;
    W(V_SYS_A) = SRAM_AT + 8;
    W(V_SYS_B) = SRAM_AT + 0x100;
    ca = FUN_8c070768(SRAM + 0x10, 0xF0) & 0xFFFF;
    cb = FUN_8c070768(SRAM + 0x108, 0xF0) & 0xFFFF;
    if (ca == (a0 & 0xFFFF)) {
        if (cb == (b0 & 0xFFFF)) return 0;
        *sysA() = FUN_8c070768(SRAM + 0x10, 0xF0) & 0xFFFF;
        sys_copy(sysA(), sysB());
        return 1;
    }
    if (cb == (b0 & 0xFFFF)) {
        /* the arcade's code takes A's data for the check here (8C0708F4: r14 is A), not B's: kept */
        *sysB() = FUN_8c070768(SRAM + 0x10, 0xF0) & 0xFFFF;
        sys_copy(sysB(), sysA());
        return 2;
    }
    {   /* 8C07081C: all of the SRAM zeroed, both checks made over zeros, the flag word kept */
        uint32_t flag = sysA()[1];
        memset(SRAM, 0, SRAM_SIZE);
        r = FUN_8c070768(SRAM + 0x10, 0xF0) & 0xFFFF;
        *sysA() = r;
        *sysB() = r;
        sysA()[1] = flag & 1;
        sysB()[1] = flag & 1;
    }
    return 3;
}
#endif  /* IKA_OWN */

/* lib.c: the library routines whose 0 would wedge the boot, with a minimal real body; the rest are stubs
   (gen_host.py). Names are Sega's. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "host.h"
#include "sh4_fpu_host.h"
#include "ta.h"

int ika_frame_count, ika_frame_limit = 60;
int ika_fpu_plain;                      /* IKA_FPU_PLAIN=1: sh4_fpu_host.h's measurement switch (main.c) */
int ika_draw_plain;                     /* the drawing's vertex maths the host's own (match/include/nj_cnk.h; main.c) */
int ika_draw_cull;                      /* the Easy strips' triangles that face away not written (nj_cnk.h; main.c) */
int ika_draw_matrix;                    /* the matrix maths the host's own while the draw routines run (nj_matrix.c; main.c) */
int ika_easy_direct;                    /* the Easy strips' corners straight to the TA's decoder (nj_cnk_strip.c; main.c) */
int ika_in_draw;                        /* the tasks' draw routines are running (match/src/task.c's task_draw_list) */
const float *ika_fsca_tab;              /* FSCA's every answer, from the model (sh4_fpu_host.h; ika_fsca_build) */
void ika_fsca_build(void)
{
    float *t = malloc(65536 * 2 * sizeof *t);
    unsigned a;
    if (!t) return;
    for (a = 0; a < 65536; a++) sh4_fsca_f(a, 0, &t[2 * a], &t[2 * a + 1]);
    ika_fsca_tab = t;
}
void ika_stat_mark(void), ika_stat_part(int), ika_stat_frame_end(int);   /* video.c: IKA_STATS */

/* the frame counter: main's loop waits here; the run ends after IKA_FRAMES of them */
int ika_menu_request;       /* the Test switch pressed (host/jvs.c): the game's own menu opened, if the title shows */

void njWaitVBlank(void)
{
    {   /* IKA_LAG_US=n (a test's): every frame takes n microseconds more, as on a slower machine (does anything the
           game does depend on how long a frame took?) */
        static long lag = -1;
        if (lag < 0) lag = getenv("IKA_LAG_US") ? atol(getenv("IKA_LAG_US")) : 0;
        if (lag > 0) {
            struct timespec a, b;
            clock_gettime(CLOCK_MONOTONIC, &a);
            do clock_gettime(CLOCK_MONOTONIC, &b);
            while ((b.tv_sec - a.tv_sec) * 1000000L + (b.tv_nsec - a.tv_nsec) / 1000 < lag);
        }
    }
    {   /* IKA_DEMOLOG=file (a test's): a line a frame while a demonstration plays (scenes 6 and 7): how far its stream
           of pad bytes is, the random seed, the stage's position, the first ship's work and how many tasks each list
           has: the same read from the arcade's program in an emulator (port/tools/fc_demo.py) shows where the
           port's play parts from the arcade's */
        static FILE *log;
        static int asked;
        if (!asked) { asked = 1; if (getenv("IKA_DEMOLOG")) log = fopen(getenv("IKA_DEMOLOG"), "w"); }
        static int every = -1;      /* IKA_DEMOLOG_ALL=1: in every scene (a game played by script, on two machines) */
        if (every < 0) every = getenv("IKA_DEMOLOG_ALL") != NULL && atoi(getenv("IKA_DEMOLOG_ALL")) != 0;
        if (log && (every || *(volatile uint32_t *)0x8C174E24 == 6 || *(volatile uint32_t *)0x8C174E24 == 7)) {
            const uint8_t *st = (const uint8_t *)0x8C1E7D24;
            uint32_t ship = *(volatile uint32_t *)0x8C1E7E88, i, n[7];
            for (i = 0; i < 7; i++) {
                uint32_t t = *(volatile uint32_t *)(0x8C174E58 + 8 * i), k = 0;
                while (t >= 0x8C000000u && t < 0x8E000000u && k < 3000) t = *(volatile uint32_t *)(t + 0x14), k++;
                n[i] = k;
            }
            fprintf(log, "%u %u %08x ", (unsigned)*(volatile uint32_t *)0x8C174E24, (unsigned)ika_frame_count,
                    (unsigned)*(volatile uint32_t *)0x8C174E90);
            for (i = 0; i < 0x60; i++) fprintf(log, "%02x", st[i]);
            fprintf(log, " |");
            for (i = 0; i < 7; i++) fprintf(log, " %u", (unsigned)n[i]);
            fprintf(log, " | ");
            if (ship >= 0x8C000000u && ship < 0x8E000000u)
                for (i = 0; i < 0x60; i++) fprintf(log, "%02x", *(volatile uint8_t *)(ship + i));
            fprintf(log, "\n");
            {   /* IKA_DEMOTASKS=from-to: for those frames every task too: its list, its update routine, its work's
                   first 0x50 bytes */
                static int lo = -1, hi;
                if (lo < 0) { lo = 0x7FFFFFFF; if (getenv("IKA_DEMOTASKS")) sscanf(getenv("IKA_DEMOTASKS"), "%d-%d", &lo, &hi); }
                if (ika_frame_count >= lo && ika_frame_count <= hi)
                    for (i = 0; i < 7; i++) {
                        uint32_t t = *(volatile uint32_t *)(0x8C174E58 + 8 * i), k = 0, b;
                        while (t >= 0x8C000000u && t < 0x8E000000u && k++ < 3000) {
                            fprintf(log, "T %u %u %08x %08x ", (unsigned)ika_frame_count, (unsigned)i, (unsigned)t, (unsigned)*(volatile uint32_t *)(t + 4));
                            for (b = 0; b < 0x50; b++) fprintf(log, "%02x", *(volatile uint8_t *)(t + 0x18 + b));
                            fprintf(log, "\n");
                            t = *(volatile uint32_t *)(t + 0x14);
                        }
                    }
            }
        }
    }
#ifndef IKA_PROG_TEST
    {   /* IKA_SPARKLOG=file (a test's): a line a frame for each of the last boss's sparks (the tasks of list 4 whose update
           is fig8_spark_update): the frame, the task, its work (0xA4 bytes), and both ships' places (+0x60, 12 bytes) */
        extern void fig8_spark_update(void *work);
        static FILE *log;
        static int asked;
        if (!asked) { asked = 1; if (getenv("IKA_SPARKLOG")) log = fopen(getenv("IKA_SPARKLOG"), "w"); }
        if (log && *(volatile uint32_t *)0x8C174E24 == 10) {
            uint32_t t = *(volatile uint32_t *)(0x8C174E58 + 8 * 4), k = 0, b, j;
            while (t >= 0x8C000000u && t < 0x8E000000u && k++ < 3000) {
                if (*(volatile uint32_t *)(t + 4) == (uint32_t)(uintptr_t)fig8_spark_update) {
                    fprintf(log, "%u %08x ", (unsigned)ika_frame_count, (unsigned)t);
                    for (b = 0; b < 0xA4; b++) fprintf(log, "%02x", *(volatile uint8_t *)(t + 0x18 + b));
                    for (j = 0; j < 2; j++) {
                        uint32_t ship = *(volatile uint32_t *)(0x8C1E7E88 + 4 * j);
                        fprintf(log, " ");
                        if (ship >= 0x8C000000u && ship < 0x8E000000u)
                            for (b = 0; b < 12; b++) fprintf(log, "%02x", *(volatile uint8_t *)(ship + 0x60 + b));
                    }
                    fprintf(log, " %08x\n", (unsigned)*(volatile uint32_t *)0x8C174E90);
                }
                t = *(volatile uint32_t *)(t + 0x14);
            }
        }
    }
#endif
    {   /* IKA_TASKLOG=file with IKA_TASKLOG_AT=from-to (a test's): for those frames every task: the frame, its list, its
           address, its update routine, the tasks before and after it */
        static FILE *log;
        static int asked, lo, hi;
        if (!asked) {
            asked = 1;
            if (getenv("IKA_TASKLOG") && getenv("IKA_TASKLOG_AT") && sscanf(getenv("IKA_TASKLOG_AT"), "%d-%d", &lo, &hi) == 2)
                log = fopen(getenv("IKA_TASKLOG"), "w");
        }
        if (log && ika_frame_count >= lo && ika_frame_count <= hi) {
            uint32_t i;
            for (i = 0; i < 7; i++) {
                uint32_t t = *(volatile uint32_t *)(0x8C174E58 + 8 * i), k = 0;
                while (t >= 0x8C000000u && t < 0x8E000000u && k++ < 3000) {
                    fprintf(log, "%u %u %08x %08x %08x %08x %u\n", (unsigned)ika_frame_count, (unsigned)i, (unsigned)t,
                            (unsigned)*(volatile uint32_t *)(t + 4), (unsigned)*(volatile uint32_t *)(t + 0x10),
                            (unsigned)*(volatile uint32_t *)(t + 0x14), (unsigned)*(volatile uint32_t *)(t - 0x1C));
                    t = *(volatile uint32_t *)(t + 0x14);
                }
            }
        }
    }
    /* IKA_TRACE=1: the scene that last started (g_mode_prev, 8C174E24), each time it changes */
    static int trace = -1;
    static uint32_t last = 0xFFFFFFFFu;
    if (trace < 0) trace = getenv("IKA_TRACE") != NULL;
    if (trace) {
        uint32_t now = *(volatile uint32_t *)0x8C174E24;
        if (now != last) {
            fprintf(stderr, "ika: frame %d: scene %u\n", ika_frame_count, (unsigned)now);
            last = now;
        }
    }
    {   /* The game's own menu (title.c's title_menu, menu state 1): ARCADE, PRACTICE with a stage chosen by left and
           right, RANKING, and the operator's pages: BOOK KEEPING, CONFIG (the screen mode, the sound, the difficulty,
           the extends, the ships, the buttons), CRT TEST, SOUND TEST; EXIT. Nothing in the arcade's code opens it
           (the board has the BIOS's test program for its settings, which the port has not): here the Test switch
           does, while the title shows its own screen (ika_menu_request, host/jvs.c). Its settings are the backup's,
           kept with the saves. The menu's state is the byte at 8C1E7D14 +10 (title_draw), the scene 8C174E24.
           IKA_MENU=1 (a test's) opens it whenever the title shows; IKA_MENU=2 as well */
        static int menu_opt = -1, by_test;
        if (menu_opt < 0) menu_opt = getenv("IKA_MENU") ? atoi(getenv("IKA_MENU")) : 0;
        if ((menu_opt || ika_menu_request) && *(volatile uint32_t *)0x8C174E24 == 2 && *(volatile uint8_t *)0x8C1E7D1E == 0) {
            *(volatile uint8_t *)0x8C1E7D1D = 0;     /* the cursor on ARCADE */
            *(volatile uint8_t *)0x8C1E7D1E = 1;
            if (ika_menu_request) { by_test = 1; fprintf(stderr, "ika: the Test switch: the game's own menu opened\n"); }
        }
        ika_menu_request = 0;                        /* (a press elsewhere than the title's own screen is let go) */
        /* what the menu starts is a game, not the attract's demo (g_attract_q, 8C174E48, cleared as the menu leaves:
           its PRACTICE otherwise runs 3,900 frames as a demo, and a button ends it): when the Test switch opened it,
           or IKA_MENU=2 */
        if ((menu_opt == 2 || by_test) && *(volatile uint32_t *)0x8C174E24 == 2 &&
            (*(volatile uint8_t *)0x8C1E7D1E == 6 || *(volatile uint8_t *)0x8C1E7D1E == 7))
            *(volatile uint8_t *)0x8C174E48 = 0;
        if (*(volatile uint32_t *)0x8C174E24 != 2) by_test = 0;
        if ((menu_opt || by_test) && trace) {        /* the menu's cursor and state, each time they change */
            static unsigned was = 0xFFFF;
            unsigned is = *(volatile uint16_t *)0x8C1E7D1D;
            if (is != was) {
                fprintf(stderr, "ika: frame %d: menu cursor %u state %u\n", ika_frame_count, is & 0xFF, is >> 8);
                was = is;
            }
        }
    }
    {   /* IKA_SCENE=n (a test's): the scene the menu's PRACTICE of stage 1 would start (g_mode 6, 8C174E28, set as the
           title leaves) is n instead: 12 the ending and its credits, 11 the attract's lesson */
        static int scene = -1;
        if (scene < 0) scene = getenv("IKA_SCENE") ? atoi(getenv("IKA_SCENE")) : 0;
        if (scene && *(volatile uint32_t *)0x8C174E24 == 2 && *(volatile uint8_t *)0x8C174E28 == 6)
            *(volatile uint8_t *)0x8C174E28 = (uint8_t)scene;
    }
    {   /* IKA_TEST_LIVES=1 (a test's): player 1's stock is put back to 3 every frame (stage_state_q.lives[0],
           8C1E7D26), so a run with nobody at the controls goes through a whole stage and its boss */
        static int lives = -1;
        if (lives < 0) lives = getenv("IKA_TEST_LIVES") && atoi(getenv("IKA_TEST_LIVES")) != 0;
        if (lives && *(volatile uint32_t *)0x8C174E24 >= 6 && *(volatile uint32_t *)0x8C174E24 <= 12)
            *(volatile uint8_t *)0x8C1E7D26 = 3;
    }
    {   /* the sampler asked for while the game runs (main.c: IKA_PROF_LATE, SIGUSR2) */
        extern void ika_prof_poll(void);
        ika_prof_poll();
    }
    ika_video_frame(ika_frame_count);        /* the last render shown, saved, paced (kmRender drew it) */
    ika_stat_mark();
    ika_snd_frame();
    ika_stat_part(2);                        /* ST_SND (video.c) */
    ika_jvs_frame();                         /* the I/O board's inputs and coin counters (jvs.c) */
    ika_backup_sync();                       /* the backup SRAM to its file when the game wrote it */
    {   /* the vertical blank's interrupt chain (Shinobi's, host/chain.c) */
        extern void ika_vblank(uint64_t now_ns);
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        ika_vblank((uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec);
    }
    {   /* the frame's sound begun on its own thread (host/snd_host.c), after the vblank's handlers touched the chip */
        extern void ika_snd_start(void);
        ika_snd_start();
    }
    ika_stat_frame_end(ika_frame_count);
    {   /* (IKA_STRIPSUM: host/ta.c) */
        extern void ika_ta_sum_print(int frame);
        extern void ika_snd_sum_print(int frame);       /* (and the sound's: host/snd_host.c) */
        if ((ika_frame_count + 1) % 250 == 0 || (ika_frame_count + 1 >= ika_frame_limit && ika_frame_limit > 0)) {
            ika_ta_sum_print(ika_frame_count + 1);
            ika_snd_sum_print(ika_frame_count + 1);
        }
    }
    if (++ika_frame_count >= ika_frame_limit && ika_frame_limit > 0) {      /* IKA_FRAMES=0: no limit */
        fprintf(stderr, "ika: %d frames run\n", ika_frame_count);
        {
            extern unsigned cnk_easy_count[4], cnk_easy_tris[2], ika_ta_stat_easy;
            fprintf(stderr, "ika: Easy textured chunks: %u plain, %u use alpha, %u two-sided, %u both; facing test: %u vertices walked, %u written, %u straight to the decoder\n",
                    cnk_easy_count[0], cnk_easy_count[1], cnk_easy_count[2], cnk_easy_count[3], cnk_easy_tris[0], cnk_easy_tris[1], ika_ta_stat_easy);
            {
                extern unsigned ika_ta_stat_kinds[10];
                const unsigned *k = ika_ta_stat_kinds;
                fprintf(stderr, "ika: vertex parameters through the queue: %u sprites, %u not drawn; packed colour %u (%u textured), "
                        "float colours %u (%u textured), intensity %u (%u textured)\n", k[0], k[1], k[2] + k[3], k[3],
                        k[4] + k[5], k[5], k[6] + k[7] + k[8] + k[9], k[7] + k[9]);
            }
            {   /* the port's own library (port/own): corners it gave the renderer itself, and what it met and does
                   not draw */
                extern unsigned ika_ta_stat_own;
                extern unsigned own_cnk_bumps __attribute__((weak)), own_cnk_undone __attribute__((weak));
                extern unsigned own_motion_undone[2] __attribute__((weak)), own_tex_undone __attribute__((weak));
                extern unsigned own_snd_undone __attribute__((weak));
                if (ika_ta_stat_own)
                    fprintf(stderr, "ika: the port's own library: %u corners straight to the renderer; not drawn: %u bump-mapped chunks as such, "
                            "%u chunks of kinds the game has none of; motion keys not read: %u quaternions, %u events; "
                            "textures of kinds not loaded: %u; sound banks sent in ways not written: %u\n", ika_ta_stat_own,
                            &own_cnk_bumps ? own_cnk_bumps : 0, &own_cnk_undone ? own_cnk_undone : 0,
                            &own_motion_undone ? own_motion_undone[0] : 0, &own_motion_undone ? own_motion_undone[1] : 0,
                            &own_tex_undone ? own_tex_undone : 0, &own_snd_undone ? own_snd_undone : 0);
            }
        }
        ika_snd_close();
        exit(0);
    }
}

/* Shinobi's heap: the region the game gives syMallocInit (sbinit.c: HEAP_AREA, HEAP_SIZE, in the NAOMI's main RAM), so
   every block is at an address in the arcade's RAM as on the board (Ninja's njSqAddress, for one, maps only those:
   its vertex buffer from the host's heap made it write through a null pointer). First fit, 32-byte aligned, the
   blocks' bookkeeping kept here (not in the game's RAM); a block is zeroed when given. A stand-in until Shinobi's own
   allocator is decompiled, which will put each block exactly where the arcade's does. Before syMallocInit, or when the
   region is full, the host's heap (and a line in the log). Weak: Sega's own allocator, decompiled (match/src/sy_malloc.c),
   takes their place when it is built in, and puts every block where the arcade's does. */
#define HEAP_MAXBLK 8192
static uint32_t heap_lo, heap_hi;
static struct { uint32_t at, size; } heap_used[HEAP_MAXBLK];   /* sorted by address */
static int heap_n;

__attribute__((weak)) void syMallocInit(void *base, unsigned size)
{
    heap_lo = ((uint32_t)(uintptr_t)base + 31) & ~31u;
    heap_hi = ((uint32_t)(uintptr_t)base + size) & ~31u;
    heap_n = 0;
    fprintf(stderr, "ika: syMallocInit: the heap %08X-%08X\n", (unsigned)heap_lo, (unsigned)heap_hi);
}
void syMallocFinish(void) { heap_n = 0; }

__attribute__((weak)) void *syMalloc(int size)
{
    uint32_t want, at;
    int i, j;
    if (size <= 0) size = 1;
    want = ((uint32_t)size + 31) & ~31u;
    if (heap_hi > heap_lo && heap_n < HEAP_MAXBLK) {
        at = heap_lo;
        for (i = 0; i <= heap_n; i++) {
            uint32_t end = i < heap_n ? heap_used[i].at : heap_hi;
            if (end >= at && end - at >= want) {
                for (j = heap_n; j > i; j--) heap_used[j] = heap_used[j - 1];
                heap_used[i].at = at; heap_used[i].size = want;
                heap_n++;
                memset((void *)(uintptr_t)at, 0, want);
                return (void *)(uintptr_t)at;
            }
            if (i < heap_n) at = heap_used[i].at + heap_used[i].size;
        }
        fprintf(stderr, "ika: syMalloc(%d): the game's heap is full; from the host's\n", size);
    }
    {
        void *p = 0;
        if (posix_memalign(&p, 32, want) != 0) return 0;
        memset(p, 0, want);
        return p;
    }
}

__attribute__((weak)) void syFree(void *p)
{
    uint32_t a = (uint32_t)(uintptr_t)p;
    int i;
    if (!p) return;
    for (i = 0; i < heap_n; i++)
        if (heap_used[i].at == a) {
            for (; i + 1 < heap_n; i++) heap_used[i] = heap_used[i + 1];
            heap_n--;
            return;
        }
    if (a < heap_lo || a >= heap_hi) free(p);       /* one from the host's heap */
}

/* Ninja's maths, as the arcade's own (8C05B408, 8C055BD4, 8C05B414, 8C05B42C): njSin and njCos are FSCA on the
   angle's low 16 bits (a turn is 65536), the sine in FR0 and the cosine in FR1; njSqrt is FSQRT of the argument
   (IEEE, exact) with the sign of a negative one put back on the root of its magnitude (0 > x is the test, so -0
   and a NaN take the first branch); njInvertSqrt is the same with FSRRA. The model's bits, through sh4_fpu_host.h. */
float njSin(int a) { float s, c; ika_fsca((unsigned)a, &s, &c); return s; }
float njCos(int a) { float s, c; ika_fsca((unsigned)a, &s, &c); return c; }
float njSqrt(float x) { return 0.0f > x ? -sqrtf(fabsf(x)) : sqrtf(x); }
float njInvertSqrt(float x) { return 0.0f > x ? -ika_fsrra(fabsf(x)) : ika_fsrra(x); }
float __sqrtf(float x) { return sqrtf(x); }

/* CodeWarrior's long division (a division by zero gives 0, as SHC's code did) */
int __l_divs(int a, int b) { return b ? a / b : 0; }
int __l_mods(int a, int b) { return b ? a % b : 0; }
unsigned __l_modu(unsigned a, unsigned b) { return b ? a % b : 0; }
unsigned __l_divu(unsigned a, unsigned b) { return b ? a / b : 0; }      /* (the test program's times) */

/* the SDK's interrupt mask (an SH-4 instruction there): there are no interrupts here */
static int imask_now;           /* SR's IMASK as the game set it (nothing is interrupted here) */
int get_imask(void) { return imask_now; }
void ika_g2dma_irq(void);       /* host/g2.c: the G2 DMA's end interrupt */
void ika_vblank_unmasked(void); /* host/chain.c: the vertical blank held while masked */
/* lowering the mask lets a pending interrupt in: the G2 DMA's end (its callback is what a library's wait on a memory
   block's status, with the mask raised and lowered each poll, is waiting for) */
int set_imask(int level)
{
    int old = imask_now;
    imask_now = level;
    if (level < old && level < 15) ika_g2dma_irq();
    if (level < 15) ika_vblank_unmasked();           /* a vertical blank held while the mask was up (host/chain.c) */
    return old;
}

/* Shinobi's memory copies and fills (sg_SyMem: syMemCopy*, syMemSet*). Every one counts in its own elements, as the
   game's code does (8C029D3C-8C029DB8: a loop of num, one element a pass, `dt r6`): syMemCopy bytes, syMemCopy2
   halfwords, syMemCopy4 words, syMemCopy8 and 16 and 32 blocks of that many bytes. (The copies here once counted
   bytes for all: syMemCopy4(m, n, 16) copied 16 bytes of a 64-byte matrix, and njRotateZCameraEx rolled stale
   entries into NaNs: the ranking's and the mode select's 3D scenes vanished) */
void syMemCopy(void *dst, const void *src, int num) { if (num > 0) memcpy(dst, src, (size_t)num); }
void syMemCopy2(void *dst, const void *src, int num) { if (num > 0) memcpy(dst, src, (size_t)num * 2); }
void syMemCopy4(void *dst, const void *src, int num) { if (num > 0) memcpy(dst, src, (size_t)num * 4); }
void syMemCopy8(void *dst, const void *src, int num) { if (num > 0) memcpy(dst, src, (size_t)num * 8); }
void syMemCopy16(void *dst, const void *src, int num) { if (num > 0) memcpy(dst, src, (size_t)num * 16); }
void syMemCopy32(void *dst, const void *src, int num) { if (num > 0) memcpy(dst, src, (size_t)num * 32); }
void syMemSet(void *dst, uint8_t dat, int num) { memset(dst, dat, (size_t)num); }
void syMemSet2(void *dst, uint16_t dat, int num) { uint16_t *d = dst; while (num-- > 0) *d++ = dat; }
void syMemSet4(void *dst, uint32_t dat, int num) { uint32_t *d = dst; while (num-- > 0) *d++ = dat; }

/* Ninja's texture DMA to the PowerVR: the port has no DMA, a texture's load is done at once (1: finished).
   For now nothing is loaded at all: Ninja's texture management is to come */
int njLoadTextureFinishDMA(void) { return 1; }

/* 8C074D0C: the SDK object calls it sscanf, but it is the C library's sprintf (it formats into the buffer through
   _fmtout), and the game's C calls it that way (-Dsscanf=ika_sprintf in the Makefile): the host's own formatting */
#include <stdarg.h>
int ika_sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsprintf(buf, fmt, ap);
    va_end(ap);
    return n;
}

/* ---- Ninja's camera motion (8C058BDC; 8C05911E _njGetMotionSangle1; 8C059530 njMotionIntLinearSA1), not decompiled
   yet: the port's own bodies, from the game's code as Ghidra and the listing read it (a stub returning nothing left
   the camera of 8C058D14, a local, as the stack had it: the ending's credits and the ranking's logo had no 3D scene).
   The motion's current slot (nj_motion_cur, 8C11F0C8) by its words: +0x0C the node's key arrays, +0x10 their counts,
   +0x14 the frame, +0x1C the factor the next getter reads, +0x20 the motion's type bits.
   8C058BDC(camera, motion, outs, frame): the camera's position, vector, roll and angle at the frame, into the four
   places outs points at; a factor the motion has no keys for (or does not have) is the camera's own (its words 0-2,
   3-5, and the two short angles at +0x18 and +0x1A). Type bit 0x40: the motion's second factor is the point looked at,
   and the vector is that less the position. Weak: the decompiled ones, when they are made, take their place. */
extern void *nj_motion_cur;
void njSetCurMotionInfoSlot(int slot);
void njStartMotionEx(const void *motion, float frame);
int njGetMotionFloat3(float *out);
void njGetMotionLinearKeys16(float frame, const void *keys, uint32_t stride, uint32_t count, const uint16_t **k0,
                             const uint16_t **k1, float *t);
#define MOT(off) (*(uint32_t *)((uint8_t *)nj_motion_cur + (off)))

__attribute__((weak)) void njMotionIntLinearSA1(const void *keys, uint32_t count, float frame, int16_t *out)
{
    const uint16_t *a, *b;
    float t;
    njGetMotionLinearKeys16(frame, keys, 4, count, &a, &b, &t);
    *out = (int16_t)(int32_t)(t * (float)(int16_t)(b[1] - a[1]) + (float)(int16_t)a[1]);
}

__attribute__((weak)) int _njGetMotionSangle1(int16_t *out)
{
    void **p = *(void ***)((uint8_t *)nj_motion_cur + 0x0C);
    uint32_t *nb = *(uint32_t **)((uint8_t *)nj_motion_cur + 0x10), k = MOT(0x1C);
    float frame;
    if (p[k] == 0) { MOT(0x1C) = k + 1; return 0; }
    memcpy(&frame, (uint8_t *)nj_motion_cur + 0x14, 4);
    njMotionIntLinearSA1(p[k], nb[k], frame, out);
    MOT(0x1C) = MOT(0x1C) + 1;
    return 1;
}

__attribute__((weak)) void FUN_8c058bdc(void *obj, void *motion, void **outs, float frame)
{
    const float *cam = obj;
    float *pos = outs[0], *vec = outs[1];
    int16_t *roll = outs[2], *ang = outs[3];
    uint32_t type;
    njSetCurMotionInfoSlot(0);
    njStartMotionEx(motion, frame);
    type = MOT(0x20);
    *roll = *(const int16_t *)((const uint8_t *)cam + 0x18);    /* (the game leaves the caller's as it was when the
                                                                    type has no roll: the camera's own here) */
    if (!(type & 1) || !njGetMotionFloat3(pos)) { pos[0] = cam[0]; pos[1] = cam[1]; pos[2] = cam[2]; }
    if (type & 0x2022) MOT(0x1C) = MOT(0x1C) + 1;
    if (type & 4) MOT(0x1C) = MOT(0x1C) + 1;
    if (type & 0x40) {
        if (njGetMotionFloat3(vec)) { vec[0] -= pos[0]; vec[1] -= pos[1]; vec[2] -= pos[2]; }
        else { vec[0] = cam[3]; vec[1] = cam[4]; vec[2] = cam[5]; }
    } else if (!(type & 8) || !njGetMotionFloat3(vec)) {
        vec[0] = cam[3]; vec[1] = cam[4]; vec[2] = cam[5];
    }
    if (type & 0x8000) MOT(0x1C) = MOT(0x1C) + 1;
    if ((type & 0x80) && !_njGetMotionSangle1(roll)) *roll = *(const int16_t *)((const uint8_t *)cam + 0x18);
    if (!(type & 0x100) || !_njGetMotionSangle1(ang)) *ang = *(const int16_t *)((const uint8_t *)cam + 0x1A);
}

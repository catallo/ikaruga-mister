/* snd_host.c: the AICA in the native Ikaruga: CvS2's emulated chip (snd/aica.c, its ARM7 interpreter and DSP) running
   the game's own driver (MANATEE.DRV, which the game loads). The chip's RAM is 8 MB, a memfd mapped at 0xA0800000 (and
   its P1 mirror 0x80800000), plain memory to the game's C and the ARM7's own RAM from address 0.
   Timing: single-threaded, on the game's. Each vertical blank (njWaitVBlank -> ika_snd_frame) the chip makes one
   frame's samples (44100 / 59.94 = 735.735, the fraction carried), the ARM7 running alongside; the samples go to SDL's
   queue (kept near IKA_SNDQ frames, default 3: a frame that would overfill it is dropped, as when the game runs
   unpaced) and to IKA_WAV. Besides, each read of an AICA register runs the ARM7 a little (IKA_AICA_RDCYC cycles,
   default 128), and ika_aica_pump(cycles) runs it for a library wait.
   Env: IKA_SOUND=0 (no chip), IKA_WAV=file, IKA_SNDQ=frames, IKA_AICA_RDCYC=n, IKA_SNDTEST=1 (ika_snd_selftest). */
#define _GNU_SOURCE
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#ifdef IKA_SDL
#include <SDL.h>
#endif
#include "aica.h"
#include "arm7.h"
#include "snd_drv.h"
#include "host.h"
#ifdef IKA_MISTER
#include "../mister/mister_front.h"
#endif

#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
#define AICA_RAM_P2 0xA0800000u
#define AICA_RAM_P1 0x80800000u
#define AICA_RAM_SIZE 0x00800000u
#define G2_BASE 0xA05F6800u
#define PAGE_BASE 0xA05F0000u
#define RATE 44100
#define FRAME_US 16683u                 /* 1e6 / 59.94 */

void host_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "snd: ");
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
}

static void *ram_block;
void *host_keep_block(size_t size)
{
    return size <= AICA_RAM_SIZE + 128 ? ram_block : NULL;
}

static int snd_on, snd_ready;
static int rd_cycles = 128;
static uint8_t code_shadow[0x8000] __attribute__((aligned(8)));     /* the ARM7's code area as the decoder last saw it */
static uint32_t shadow_n;

/* the game's C writes the driver and its commands as plain stores; the ARM7's decoded words that those changed are
   dropped before it runs (the sound CPU's own stores are tracked as they happen) */
static void sync_code(void)
{
    uint32_t n = arm7_code_limit(), i;
    if (n > sizeof code_shadow) n = sizeof code_shadow;
    if (!memcmp(code_shadow, ram_block, n)) return;
    {   /* the words that changed (as words: a memcmp a word was 0.5 ms of a heavy frame on the DE10, the game writing
           the driver's commands every frame) */
        const uint32_t *now = (const uint32_t *)ram_block;
        uint32_t *was = (uint32_t *)(void *)code_shadow;
        for (i = 0; i < (n + 3) / 4; i++)
            if (was[i] != now[i]) {
                arm7_code_written(i * 4, 4);
                was[i] = now[i];
            }
    }
    shadow_n++;
}

/* ---- the memory ---- */

int ika_aica_map(void)
{
    static int done;
    int fd;
    void *a;
    if (done) return 0;
    done = 1;
    if (getenv("IKA_SOUND") && atoi(getenv("IKA_SOUND")) == 0) return 0;
    fd = memfd_create("aica-ram", 0);
    if (fd < 0 || ftruncate(fd, AICA_RAM_SIZE + 4096) < 0) { perror("aica memfd"); return -1; }
    a = mmap((void *)AICA_RAM_P2, AICA_RAM_SIZE + 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED_NOREPLACE, fd, 0);
    if (a != (void *)AICA_RAM_P2) {
        fprintf(stderr, "ika: the AICA's RAM at %08X: %s\n", AICA_RAM_P2, strerror(errno));
        return -1;
    }
    mmap((void *)AICA_RAM_P1, AICA_RAM_SIZE + 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED_NOREPLACE, fd, 0);
    ram_block = a;
    if (!aica_init(1)) { fprintf(stderr, "ika: aica_init failed\n"); return -1; }
    if (getenv("IKA_MIXFAST")) aica_set_mix_fast(atoi(getenv("IKA_MIXFAST")));
    /* the NAOMI's boot ROM leaves the chip in 8 MB mode (bit 9 of 0x702800) before any game code runs; the self-test
       sets it the same way. Without it the driver finds the wrong memory and never answers. */
    aica_sh4_write32(0xA0702800, 0x200);
    arm7_track(1);
    arm7_fiq_fast(1);
    if (getenv("IKA_AICALOG")) { extern void ika_aica_log_write(uint32_t, uint32_t, uint32_t); aica_write_log = ika_aica_log_write; }
    snd_on = snd_ready = 1;
    fprintf(stderr, "ika: AICA RAM (8 MB) at %08X, the chip's ARM7 interpreted, in reset\n", AICA_RAM_P2);
    if (getenv("IKA_AICA_RDCYC")) rd_cycles = atoi(getenv("IKA_AICA_RDCYC"));
#ifdef IKA_MISTER
    {   /* IKA_ARMJIT2=mode: the sound CPU translated to the A9's own code (CvS2's second translator: 1 ALU and branches, 2
           loads, 4 stores, 8 LDM and STM, 16 each block checked against the interpreter); IKA_ARMJIT=1 the first */
        extern void arm7_translate(int on), arm7_translate2(int mode);
        const char *j2 = getenv("IKA_ARMJIT2"), *j1 = getenv("IKA_ARMJIT");
        if (j2 && atoi(j2)) { arm7_translate2(atoi(j2)); fprintf(stderr, "ika: the sound CPU's translator (2), mode %d\n", atoi(j2)); }
        if (j1 && atoi(j1)) { arm7_translate(1); fprintf(stderr, "ika: the sound CPU's translator (1)\n"); }
    }
#endif
    return 0;
}

#ifdef IKA_MISTER
/* the sound CPU's translators' code (snd/arm7_jit*.c, CvS2's, made for the 3DS): 1 MB of memory that may be written and
   run, and the caches made to agree after a write (the A9's instruction cache does not see the data cache's writes) */
void *host_code(uint32_t *size)
{
    static void *code;
    if (code == NULL) {
        void *p = mmap(NULL, 1u << 20, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) return NULL;
        code = p;
    }
    *size = 1u << 20;
    return code;
}
void host_code_flush(void *p, uint32_t size)
{
    __builtin___clear_cache((char *)p, (char *)p + size);
}
#endif

/* run the ARM7 for about this many of its cycles with no sample made (a library's wait, a register poll) */
/* the ARM7's code area is compared with its shadow only when something may have written it: a G2 copy or a DMA
   into AICA RAM (ika_aica_code_dirty, from host/g2.c), and otherwise every 4096 pumps for the library's plain stores
   (a full compare on every pump made the library's waits crawl) */
static int code_dirty = 1;
void ika_aica_code_dirty(void) { code_dirty = 1; }

#define PEND_MAX 4096
static int16_t pend[PEND_MAX * 2];
static int pend_n, pump_acc;

/* ---- the sound made on a thread of its own (the MiSTer's: IKA_SNDTHREAD, on there by default) ----
   As CvS2's MiSTer port does: a frame's samples (the ARM7 and the mixing, about a third of a frame's time on the
   DE10's ARM) are made on the second core while the game runs its next step on the first. The game's calls that
   touch the chip keep their order: a write to its registers while a frame is being made is kept and applied right
   after it (in order); a read reads the chip as it is (the board's SH-4 reads it while the ARM7 runs), and a library's
   wait leaves the ARM7 to the thread while it runs (and runs it itself when the thread is idle). The game's plain stores into the sound RAM (the driver's command queues) meet the ARM7 as on the board,
   where the SH-4 and the ARM7 share that RAM while both run. */
#include <pthread.h>
static int threaded = -1;
static pthread_t maker;
static pthread_mutex_t mk_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t mk_cv = PTHREAD_COND_INITIALIZER;
static int mk_busy, mk_go, mk_quit, mk_job;
static uint32_t mk_n;
#define MK_DEF 512
static struct { uint32_t a, v, mask; int size; } mk_def[MK_DEF];
static int mk_def_n;
uint64_t ika_snd_settle_ns;          /* the game's time waiting for the sound's thread (video.c's log) */
static void settle(void)
{
    struct timespec a, b;
    if (threaded <= 0 || pthread_equal(pthread_self(), maker)) return;
    pthread_mutex_lock(&mk_lock);
    if (mk_busy) {
        clock_gettime(CLOCK_MONOTONIC, &a);
        while (mk_busy) pthread_cond_wait(&mk_cv, &mk_lock);
        clock_gettime(CLOCK_MONOTONIC, &b);
        ika_snd_settle_ns += (uint64_t)(b.tv_sec - a.tv_sec) * 1000000000u + (uint64_t)b.tv_nsec - (uint64_t)a.tv_nsec;
    }
    pthread_mutex_unlock(&mk_lock);
}

/* the frame-time log's count of the waits (video.c: the late frames' pump field) */
uint64_t ika_pump_ns;
unsigned ika_pump_calls, ika_pump_samples;
static void pump_body(int cycles);
static unsigned trace_pumps;        /* IKA_SNDTRACE's count */
void ika_aica_pump(int cycles)
{
    struct timespec a, b;
    if (!snd_ready) return;
    trace_pumps++;
    /* a frame being made on the sound's thread: its ARM7 is running, as the board's runs beside the SH-4, so the
       wait goes on without running it here (it is run here, as before, when the thread is idle) */
    if (threaded > 0 && __atomic_load_n(&mk_busy, __ATOMIC_ACQUIRE)) { ika_pump_calls++; return; }
    clock_gettime(CLOCK_MONOTONIC, &a);
    pump_body(cycles);
    clock_gettime(CLOCK_MONOTONIC, &b);
    ika_pump_ns += (uint64_t)(b.tv_sec - a.tv_sec) * 1000000000u + (uint64_t)b.tv_nsec - (uint64_t)a.tv_nsec;
    ika_pump_calls++;
}
static void pump_body(int cycles)
{
    static unsigned pumps;
    if (code_dirty || (++pumps & 4095) == 0) {
        sync_code();
        code_dirty = 0;
    }
    /* time passes for the chip while the library waits: its timers (the driver's tempo, its FIQ) count samples, and
       aica_run_cpu alone never advances them, so the driver would sit in its idle loop for ever. The samples made here
       are kept and make up the next frame's. */
    pump_acc += cycles;
    if (pump_acc >= 64) {
        int n = pump_acc / 64;
        pump_acc -= n * 64;
        if (n > 64) n = 64;
        if (pend_n + n > PEND_MAX) {                  /* too long a wait: the oldest go */
            int drop = pend_n + n - PEND_MAX;
            memmove(pend, pend + drop * 2, (pend_n - drop) * 4);
            pend_n -= drop;
        }
        aica_render(pend + pend_n * 2, n);
        pend_n += n;
        ika_pump_samples += n;
    } else aica_run_cpu(cycles);
}
void ika_aica_pump_us(int us) { ika_aica_pump(us * 22 + us / 2); }       /* 22.5792 MHz */

/* ---- the G2 bus: 0xA05F6800-0xA05F68FF. The page is plain memory (ika_regs_map); the words with a hardware answer ---- */
#define PG(a) (*(volatile uint32_t *)(uintptr_t)(a))

static void g2_dma(int ch)         /* a DMA's start: done at once (the 4 channels' registers at 0x20 apart) */
{
    uint32_t b = G2_BASE + ch * 0x20;
    uint32_t aica = PG(b) & 0x1FFFFFFF, sh = PG(b + 4) & 0x1FFFFFFF, len = PG(b + 8) & 0x7FFFFFFF, dir = PG(b + 12) & 1;
    /* only the AICA's RAM (0x00800000-) is moved; the SH-4's side is the NAOMI's RAM (0x0C000000-) */
    if (ch == 0 && snd_ready && aica >= 0x00800000u && aica - 0x00800000u + len <= AICA_RAM_SIZE &&
        sh >= 0x0C000000u && sh - 0x0C000000u + len <= 0x02000000u) {
        uint8_t *p = (uint8_t *)ram_block + (aica - 0x00800000u), *q = (uint8_t *)(uintptr_t)(0x8C000000u + sh - 0x0C000000u);
        if (dir) memcpy(q, p, len); else memcpy(p, q, len);
    }
    if (PG(b + 8) & 0x80000000u) PG(b + 0x14) = 0;       /* ADEN cleared after the length's bit 31 */
    PG(b + 0x18) = 0;                                    /* ADST: done */
}

static uint32_t g2_rd(uint32_t a, int size)
{
    uint32_t off = a - G2_BASE;
    uint32_t w = PG(a & ~3u);
    if (off == 0x8C) w = 0;                                          /* the FIFO empty */
    if (off == 0x18 || off == 0x38 || off == 0x58 || off == 0x78) w = 0;     /* a DMA's start: it is done */
    if (rd_cycles > 0) ika_aica_pump(rd_cycles);
    return size == 4 ? w : size == 2 ? w >> (a & 2) * 8 & 0xFFFF : w >> (a & 3) * 8 & 0xFF;
}

static void g2_wr(uint32_t a, uint32_t v, int size)
{
    uint32_t off = a - G2_BASE, w = PG(a & ~3u);
    if (size == 4) w = v;
    else if (size == 2) w = (w & ~(0xFFFFu << (a & 2) * 8)) | v << (a & 2) * 8;
    else w = (w & ~(0xFFu << (a & 3) * 8)) | v << (a & 3) * 8;
    PG(a & ~3u) = w;
    if (off == 0x18 || off == 0x38 || off == 0x58 || off == 0x78) {
        if (w & 1) g2_dma(off >> 5);
    }
}

/* the AICA's real-time clock (0xA0710000): seconds since 1950-01-01, the high 16 bits at +0, the low at +4; +8 bit 0
   enables a write, after which the high half then the low half set it (the BIOS sets it; the game reads it, e.g. the
   NAOMI library's total time). The host's clock with the offset a write made */
static int64_t rtc_offset;
static int rtc_we, rtc_hi_written;
static uint32_t rtc_pending_hi;
static uint32_t rtc_now(void)
{
    return (uint32_t)((int64_t)time(0) + 631152000 + rtc_offset);      /* 1950 to 1970: 7,305 days */
}
static uint32_t rtc_rd(uint32_t a)
{
    uint32_t t = rtc_now();
    switch (a & 0xC) {
    case 0: return t >> 16;
    case 4: return t & 0xFFFF;
    default: return 0;
    }
}
static void rtc_wr(uint32_t a, uint32_t v)
{
    switch (a & 0xC) {
    case 8: rtc_we = v & 1; break;
    case 0: if (rtc_we) { rtc_pending_hi = v & 0xFFFF; rtc_hi_written = 1; } break;
    case 4:
        if (rtc_we && rtc_hi_written) {
            uint32_t want = rtc_pending_hi << 16 | (v & 0xFFFF);
            rtc_offset += (int64_t)want - (int64_t)rtc_now();
            rtc_we = rtc_hi_written = 0;
        }
        break;
    }
}

static void reg_write(uint32_t a, uint32_t v, int size)
{
    sync_code();                             /* the ARM7 about to be released from reset, or fed a command */
    if (size == 4) aica_sh4_write32(a & ~3u, v);
    else if (size == 2) { if (!(a & 2)) aica_sh4_write_reg(a, v, 0xFFFF); }
    else aica_sh4_write_reg(a, v << (a & 1) * 8, 0xFFu << (a & 1) * 8);
}

uint32_t ika_aica_rd(uint32_t a, int size)
{
    if ((a & 0xFFFF0000u) == 0xA0710000u) return rtc_rd(a);
    if ((a & 0xFFFFFF00u) == G2_BASE) return g2_rd(a, size);
    if ((a & 0xFFF00000u) == 0xA0700000u) {
        uint32_t w;
        if (!snd_ready) return 0;
        if (rd_cycles > 0) ika_aica_pump(rd_cycles);
        w = aica_sh4_read32(a & ~3u);        /* while the thread makes a frame: read as the board's SH-4 reads */
        return size == 4 ? w : size == 2 ? w >> (a & 2) * 8 & 0xFFFF : w >> (a & 3) * 8 & 0xFF;
    }
    if (a >= AICA_RAM_P2 && a < AICA_RAM_P2 + AICA_RAM_SIZE && snd_ready) {      /* not what the macros are for */
        uint32_t w = 0;
        memcpy(&w, (uint8_t *)ram_block + (a - AICA_RAM_P2), size);
        return w;
    }
    return size == 4 ? *(volatile uint32_t *)(uintptr_t)a : size == 2 ? *(volatile uint16_t *)(uintptr_t)a : *(volatile uint8_t *)(uintptr_t)a;
}

void ika_aica_wr(uint32_t a, uint32_t v, int size)
{
    if ((a & 0xFFFF0000u) == 0xA0710000u) { rtc_wr(a, v); return; }
    if ((a & 0xFFFFFF00u) == G2_BASE) { g2_wr(a, v, size); return; }
    if ((a & 0xFFF00000u) == 0xA0700000u) {
        if (!snd_ready) return;
        if (threaded > 0) {                  /* a frame being made: kept, and applied right after it */
            int kept = 0;
            pthread_mutex_lock(&mk_lock);
            if (mk_busy && mk_def_n < MK_DEF) {
                mk_def[mk_def_n].a = a, mk_def[mk_def_n].v = v, mk_def[mk_def_n].size = size;
                mk_def_n++;
                kept = 1;
            }
            pthread_mutex_unlock(&mk_lock);
            if (kept) return;
            settle();
        }
        reg_write(a, v, size);
        return;
    }
    if (a >= AICA_RAM_P2 && a < AICA_RAM_P2 + AICA_RAM_SIZE && snd_ready) {
        memcpy((uint8_t *)ram_block + (a - AICA_RAM_P2), &v, size);
        return;
    }
    if (size == 4) *(volatile uint32_t *)(uintptr_t)a = v;
    else if (size == 2) *(volatile uint16_t *)(uintptr_t)a = (uint16_t)v;
    else *(volatile uint8_t *)(uintptr_t)a = (uint8_t)v;
}

/* ---- the output: the WAV, SDL's queue ---- */
static FILE *wav;
static uint32_t wav_samples;
/* IKA_STRIPSUM=1 (host/ta.c's sums of the strips, printed every 250 frames): with them a sum of every sample the chip
   has made, so that two builds that print the same lines made the same sound */
static uint32_t sample_sum = 2166136261u;
static uint32_t total_samples, nonzero_samples, peak;
void ika_snd_sum_print(int frame)
{
    static int on = -1;
    if (on < 0) on = getenv("IKA_STRIPSUM") && atoi(getenv("IKA_STRIPSUM")) != 0;
    if (on && snd_ready) fprintf(stderr, "ika: sound to frame %d: %08x (%u samples)\n", frame, (unsigned)sample_sum, (unsigned)total_samples);
}
static uint32_t frames_made, dropped, underruns;

static void put32(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
static void wav_header(void)
{
    uint8_t h[44] = { 'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0, 0,0,0,0,0,0,0,0, 4,0,16,0,'d','a','t','a' };
    put32(h + 4, 36 + wav_samples * 4); put32(h + 24, RATE); put32(h + 28, RATE * 4); put32(h + 40, wav_samples * 4);
    fseek(wav, 0, SEEK_SET); fwrite(h, 1, 44, wav); fseek(wav, 0, SEEK_END);
}

#ifdef IKA_SDL
static SDL_AudioDeviceID dev;
static int dev_started;
#endif

static void out_open(void)
{
    static int tried;
    const char *w;
    if (tried) return;
    tried = 1;
    if ((w = getenv("IKA_WAV")) != NULL) {
        wav = fopen(w, "wb");
        if (wav) wav_header();
    }
#ifdef IKA_SDL
    if (!(getenv("IKA_NOAUDIO") && atoi(getenv("IKA_NOAUDIO")))) {
        SDL_AudioSpec want, have;
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
            memset(&want, 0, sizeof want);
            want.freq = RATE; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 512;
            dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);     /* no conversion in SDL's way: it resamples itself */
            if (!dev) fprintf(stderr, "ika: no audio device (%s)\n", SDL_GetError());
            else fprintf(stderr, "ika: audio %s, %d Hz, buffer %d\n", SDL_GetCurrentAudioDriver(), have.freq, have.samples);
        } else fprintf(stderr, "ika: no audio (%s)\n", SDL_GetError());
    }
#endif
}

static void out_put(const int16_t *s, int n)
{
    int i;
    for (i = 0; i < n * 2; i++) {
        uint32_t m = s[i] < 0 ? -s[i] : s[i];
        if (m) nonzero_samples++;
        if (m > peak) peak = m;
    }
    total_samples += n;
    {   /* (every sample made, folded: ika_snd_sum_print) */
        const uint8_t *b = (const uint8_t *)s;
        for (i = 0; i < n * 4; i++) sample_sum = (sample_sum ^ b[i]) * 16777619u;
    }
    if (wav) { fwrite(s, 4, n, wav); wav_samples += n; }
#ifdef IKA_MISTER
    mister_audio_put(s, n);             /* MrAudio, resampled and stretched to keep its queue (port/mister) */
#endif
#ifdef IKA_SDL
    if (dev) {
        static int q = -1;
        uint32_t queued = SDL_GetQueuedAudioSize(dev);
        if (q < 0) q = getenv("IKA_SNDQ") ? atoi(getenv("IKA_SNDQ")) : 3;
        if (queued > (uint32_t)(q + 8) * 736 * 4) dropped++;          /* unpaced, or the device is far behind */
        else {
            /* the samples come at the real time's rate (ika_snd_frame), as the AICA's own clock makes them on the
               board, so the queue stays near q frames by itself; what is left is the drift between the device's
               clock and the host's: a linear resampling of at most 0.5% (inaudible) holds it. (It once stretched by
               up to 6% to cover the frames the game was late: the music's pitch dropped in every slowdown) */
            static int16_t rs[2 * 8192 * 2];
            double err = q - queued / (736.0 * 4), r = 1.0 + 0.002 * err;
            int m, k;
            if (!dev_started) r = 1.0;
            if (r > 1.005) r = 1.005;
            if (r < 0.995) r = 0.995;
            m = (int)(n * r + 0.5);
            if (m > 8192 * 2 - 2) m = 8192 * 2 - 2;
            for (k = 0; k < m; k++) {
                double x = (double)k * n / m;
                int i0 = (int)x, i1 = i0 + 1 < n ? i0 + 1 : i0;
                double f = x - i0;
                rs[k * 2] = (int16_t)(s[i0 * 2] + (s[i1 * 2] - s[i0 * 2]) * f);
                rs[k * 2 + 1] = (int16_t)(s[i0 * 2 + 1] + (s[i1 * 2 + 1] - s[i0 * 2 + 1]) * f);
            }
            if (!dev_started && queued >= (uint32_t)q * 736 * 4) { SDL_PauseAudioDevice(dev, 0); dev_started = 1; }
            if (dev_started && queued == 0) underruns++;
            SDL_QueueAudio(dev, rs, m * 4);
        }
    }
#endif
}

/* one frame's samples (the game's vertical blank) */
/* n samples made (the waits' first) and sent out */
/* the frame-time log's (video.c): what a frame's sound took to make, in its thread's CPU time and by the clock (the
   last made), and how many samples */
uint32_t ika_snd_job_cpu_us, ika_snd_job_wall_us, ika_snd_job_samples;
static uint64_t job_ns(clockid_t c)
{
    struct timespec t;
    clock_gettime(c, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}
static void render_job_made(uint32_t n);
static void render_job(uint32_t n)
{
    uint64_t c0 = job_ns(CLOCK_THREAD_CPUTIME_ID), w0 = job_ns(CLOCK_MONOTONIC);
    render_job_made(n);
    ika_snd_job_cpu_us = (uint32_t)((job_ns(CLOCK_THREAD_CPUTIME_ID) - c0) / 1000u);
    ika_snd_job_wall_us = (uint32_t)((job_ns(CLOCK_MONOTONIC) - w0) / 1000u);
    ika_snd_job_samples = n;
}
static void render_job_made(uint32_t n)
{
    static int16_t buf[2 * 8192];
    if (pend_n >= (int)n) {                         /* the waits already made this frame's time */
        memcpy(buf, pend, n * 4);
        memmove(pend, pend + n * 2, (pend_n - n) * 4);
        pend_n -= n;
    } else {
        memcpy(buf, pend, pend_n * 4);
        aica_render(buf + pend_n * 2, (int)n - pend_n);
        pend_n = 0;
    }
    frames_made++;
    out_put(buf, (int)n);
}

static void *maker_main(void *arg)
{
    (void)arg;
    pthread_setname_np(pthread_self(), "SDLAudio");     /* the name Pinedra's PND_AUDIO_CORE places (CvS2's) */
#ifdef IKA_MISTER
    {   /* ahead of MiSTer's main program on CPU 1, as Pinedra's driver thread is (nice -10; gibletto's mister_audio.c:
           behind it a frame's sound can take a frame or more while the driver is busy); IKA_SNDNICE=N another */
        const char *n = getenv("IKA_SNDNICE");
        setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), n ? atoi(n) : -10);
    }
#endif
    for (;;) {
        int i;
        pthread_mutex_lock(&mk_lock);
        while (!mk_go && !mk_quit) pthread_cond_wait(&mk_cv, &mk_lock);
        mk_go = 0;
        if (mk_quit) { mk_busy = 0; pthread_cond_broadcast(&mk_cv); pthread_mutex_unlock(&mk_lock); break; }
        pthread_mutex_unlock(&mk_lock);
        render_job(mk_n);
        pthread_mutex_lock(&mk_lock);
        for (i = 0; i < mk_def_n; i++) reg_write(mk_def[i].a, mk_def[i].v, mk_def[i].size);
        mk_def_n = 0;
        mk_busy = 0;
        pthread_cond_broadcast(&mk_cv);
        pthread_mutex_unlock(&mk_lock);
    }
    return 0;
}

void ika_snd_frame(void)
{
    static uint64_t frac;
    static int realtime = -1;
    static uint64_t last_ns;
    uint64_t us = FRAME_US;
    uint32_t n;
    if (!snd_ready) return;
    settle();                                /* the last frame's samples finished (and its kept writes applied) */
    {   /* IKA_SNDTRACE=1: a line a frame, to find where two builds' sound parts: the reads of sound memory that ran
           the ARM7 since the last frame, and a sum of the driver's own first 64 KB (its work, the ports' records,
           the commands' buffer) */
        static int trace = -1;
        static unsigned frames, last_calls;
        if (trace < 0) trace = getenv("IKA_SNDTRACE") ? atoi(getenv("IKA_SNDTRACE")) : 0;
        if (trace) {
            const uint8_t *m = (const uint8_t *)(uintptr_t)AICA_RAM_P2;
            uint32_t h = 2166136261u, i;
            for (i = 0; i < 0x10000; i++) h = (h ^ m[i]) * 16777619u;
            fprintf(stderr, "sndtrace %u: %u reads, %08x\n", frames, trace_pumps - last_calls, (unsigned)h);
            if (trace > 1 && frames == (unsigned)trace && getenv("IKA_SNDDUMP")) {   /* (sound memory at that frame, to a file) */
                FILE *f = fopen(getenv("IKA_SNDDUMP"), "wb");
                if (f) { fwrite(m, 1, AICA_RAM_SIZE, f); fclose(f); }
            }
        }
        frames++, last_calls = trace_pumps;
    }
    out_open();
    sync_code();
    /* how much sound this call makes: the real time since the last call when the game plays paced to a sound device
       (the AICA keeps its own clock on the board: the game's slowdown does not slow the sound), else one frame's
       (IKA_FPS=0, a WAV, no device: the same samples for the same frames, as the tests compare them) */
    if (realtime < 0) {
#ifdef IKA_SDL
        realtime = dev && !wav && !(getenv("IKA_FPS") && atoi(getenv("IKA_FPS")) == 0);
#elif defined(IKA_MISTER)
        realtime = mister_audio_on() && !wav && !(getenv("IKA_FPS") && atoi(getenv("IKA_FPS")) == 0);
#else
        realtime = 0;                                /* no device here */
#endif
        {
            const char *t = getenv("IKA_SNDTHREAD");
#ifdef IKA_MISTER
            int want = t ? atoi(t) != 0 : 1;
#else
            int want = t && atoi(t) != 0;
#endif
            threaded = want && realtime && pthread_create(&maker, 0, maker_main, 0) == 0;
            fprintf(stderr, "ika: the sound made %s\n", threaded ? "on a thread of its own" : "on the game's thread");
        }
    }
    if (realtime) {
        struct timespec ts;
        uint64_t now;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        now = (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
        if (last_ns) {
            us = (now - last_ns) / 1000u;
            if (us > 6u * FRAME_US) us = 6u * FRAME_US;      /* a stall (a debugger, a load): at most 100 ms at once */
        }
        last_ns = now;
    }
    frac += (uint64_t)RATE * us;
    n = (uint32_t)(frac / 1000000u);
    frac -= (uint64_t)n * 1000000u;
    if (n > 8000) n = 8000;
    if (threaded > 0) {                             /* made on the thread, from the frame's end (ika_snd_start) */
        if (mk_job) render_job(mk_n);               /* last frame's, never started: made here */
        mk_n = n, mk_job = 1;
        return;
    }
    render_job(n);
}

/* the end of the frame's vertical blank (lib.c, after the game's interrupt handlers, whose sound library reads and
   writes the chip): the frame's samples begun on the sound's thread */
void ika_snd_start(void)
{
    if (threaded <= 0 || !mk_job) return;
    pthread_mutex_lock(&mk_lock);
    mk_job = 0;
    mk_busy = mk_go = 1;
    pthread_cond_broadcast(&mk_cv);
    pthread_mutex_unlock(&mk_lock);
}

void ika_snd_close(void)
{
    if (!snd_ready) return;
    settle();
    if (threaded > 0) {
        pthread_mutex_lock(&mk_lock);
        mk_quit = 1;
        pthread_cond_broadcast(&mk_cv);
        pthread_mutex_unlock(&mk_lock);
        pthread_join(maker, 0);
        threaded = 0;
    }
    if (wav) { wav_header(); fclose(wav); wav = NULL; }
    fprintf(stderr, "ika: sound: %u frames, %u samples (%u non-zero), peak %u, ARM7 %llu cycles, %u frames dropped, %u underruns\n",
            frames_made, total_samples, nonzero_samples, peak, (unsigned long long)arm7_cycles(), dropped, underruns);
#ifdef IKA_SDL
    if (dev) { SDL_CloseAudioDevice(dev); dev = 0; }
#endif
    snd_ready = 0;
}

/* ---- the self-test (IKA_SNDTEST=1) ----
   1. MANATEE.DRV (its 0x20-byte SDRV header off) into the AICA's RAM at 0, as the library would; the mode word
      (0x702800: 8 MB); the ARM7 out of reset (0x702C00); run frames; show the driver is alive: the ARM7's pc moves in
      its code, it writes the chip's registers, its timer interrupts come.
   2. A tone on channel 63 written straight into the chip's registers from the SH-4's side, through the same macros
      the library uses, to show the sample path and the output (a 441 Hz square-ish wave from a PCM16 loop). */
#include "port_aica_host.h"
#ifndef IKA_DISC_DIR
#define IKA_DISC_DIR "../work/romfs"
#endif
static unsigned reg_writes;
static void count_write(uint32_t off, uint32_t v, uint32_t mask) { (void)off; (void)v; (void)mask; reg_writes++; }

/* the self-test's frames at the game's 59.94 Hz (unless IKA_FPS=0), so its sound is heard as it is made */
static void st_pace(void)
{
    static double next = 0;
    struct timespec ts;
    double now;
    if (getenv("IKA_FPS") && atoi(getenv("IKA_FPS")) == 0) return;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    now = ts.tv_sec + ts.tv_nsec / 1e9;
    if (next == 0 || now > next + 0.1) next = now;
    next += 1001.0 / 60000.0;
    if (next > now) {
        double d = next - now;
        ts.tv_sec = (time_t)d;
        ts.tv_nsec = (long)((d - (double)ts.tv_sec) * 1e9);
        nanosleep(&ts, NULL);
    }
}

/* the self-test's frame: the chip's samples, then the wait */
static void st_frame(void) { ika_snd_frame(); st_pace(); }

int ika_snd_selftest(void)
{
    char path[512];
    FILE *f;
    static uint8_t drv[0x20000];
    size_t n;
    int fr, i, pc_moved = 0;
    uint32_t pc0 = 0, pcs[8] = { 0 };
    int16_t *tone;

    if (!snd_ready) { fprintf(stderr, "ika: sndtest: no sound (IKA_SOUND=0?)\n"); return 1; }
    snprintf(path, sizeof path, "%s/MANATEE.DRV", getenv("IKA_DISC") ? getenv("IKA_DISC") : IKA_DISC_DIR);
    f = fopen(path, "rb");
    if (!f) { perror(path); return 1; }
    n = fread(drv, 1, sizeof drv, f);
    fclose(f);
    fprintf(stderr, "ika: sndtest: %s, %zu bytes (%.4s)\n", path, n, drv);
    memcpy((void *)AICA_RAM_P2, drv + 0x20, n - 0x20);
    aica_write_log = count_write;
    AICA_WR32(0xA0702800, 0x200);             /* 8 MB mode, master volume 0 until the driver sets it */
    if (!getenv("IKA_SNDTEST_NODRV")) AICA_WR32(0xA0702C00, 0);                 /* the ARM7 out of reset */
    for (fr = 0; fr < 120; fr++) {
        st_frame();
        if (fr < 8) pcs[fr] = arm7_pc();
        if (fr == 0) pc0 = arm7_pc();
        if (arm7_pc() != pc0) pc_moved = 1;
        if (fr == 20 || fr == 119) fprintf(stderr, "ika: sndtest: frame %d: ARM7 pc %08X, %llu cycles, %u register writes, MVOL reg %04X, ram[0..3] %08X\n",
                                           fr, arm7_pc(), (unsigned long long)arm7_cycles(), reg_writes,
                                           AICA_RD32(0xA0702800) & 0xFFFF, *(uint32_t *)AICA_RAM_P2);
    }
    fprintf(stderr, "ika: sndtest: driver %s (the ARM7's pc %s over the first frames)\n", arm7_cycles() > 1000 ? "running" : "not running",
            pc_moved ? "moves" : "does not move");
    for (i = 0; i < 8; i++) fprintf(stderr, " %05X", pcs[i]);
    fputc('\n', stderr);
    /* the tone */
    {
        uint32_t sa = 0x00400000u, ch = 0xA0700000u + 63 * 0x80;
        tone = (int16_t *)(uintptr_t)(AICA_RAM_P2 + sa);
        for (i = 0; i < 100; i++) tone[i] = (int16_t)(i < 50 ? 12000 : -12000);
        AICA_WR32(0xA0702800, 0x200 | 15);
        AICA_WR32(ch + 0x04, sa & 0xFFFF);
        AICA_WR32(ch + 0x08, 0);
        AICA_WR32(ch + 0x0C, 100);
        AICA_WR32(ch + 0x10, 31);                         /* AR 31, no decay */
        AICA_WR32(ch + 0x14, 31);                         /* RR 31 */
        AICA_WR32(ch + 0x18, 0);                          /* the sample rate, 44100 */
        AICA_WR32(ch + 0x24, 0x0F00);                     /* DISDL 15, centre */
        AICA_WR32(ch + 0x28, 0x0020);                     /* TL 0, the low-pass filter off (LPOFF) */
        AICA_WR32(ch + 0x00, 0x8000 | 0x4000 | 0x200 | (sa >> 16));  /* KYONEX, KYONB, loop, 16-bit PCM */
        fprintf(stderr, "ika: sndtest: tone %p chip %p: %d %d\n", (void*)tone, (void*)aica_sh4_ptr(0x00800000u + sa), tone[0], *(int16_t*)aica_sh4_ptr(0x00800000u + sa));
        fprintf(stderr, "ika: sndtest: ch63 reg0 %04X reg4 %04X reg10 %04X reg24 %04X reg28 %04X; MVOL %04X\n", AICA_RD32(ch), AICA_RD32(ch+4), AICA_RD32(ch+0x10), AICA_RD32(ch+0x24), AICA_RD32(ch+0x28), AICA_RD32(0xA0702800));
        for (fr = 0; fr < 180; fr++) st_frame();             /* three seconds of the tone */
        if (getenv("IKA_SNDDUMP")) aica_dump(host_log);
        AICA_WR32(ch + 0x00, 0x8000 | (sa >> 16) | 0x200); /* key off */
        for (fr = 0; fr < 30; fr++) st_frame();
    }
#ifdef IKA_SDL
    /* what is still queued is played before the end (at most a second) */
    for (fr = 0; dev && fr < 100 && SDL_GetQueuedAudioSize(dev) > 0; fr++) SDL_Delay(10);
#endif
    ika_snd_close();
    return 0;
}

/* IKA_AICALOG=1: the chip's register writes that matter for whether anything sounds: the master volume (0x2800) and
   each channel's key on or off (a channel's word 0 with KYONEX, bit 15), with the frame they come in */
void ika_aica_log_write(uint32_t off, uint32_t v, uint32_t mask)
{
    extern int ika_frame_count;
    static unsigned keyons;
    (void)mask;
    off &= 0xFFFF;
    if (off == 0x2800) fprintf(stderr, "ika: aica: frame %d: MVOL/mode %04X\n", ika_frame_count, (unsigned)(v & 0xFFFF));
    else if (off < 0x2000 && (off & 0x7F) == 0 && (v & 0x8000)) {
        if ((v & 0x4000) || keyons++ < 60)
            fprintf(stderr, "ika: aica: frame %d: channel %u key %s (word %04X)\n", ika_frame_count, (unsigned)(off >> 7),
                    (v & 0x4000) ? "on" : "off", (unsigned)(v & 0xFFFF));
    }
}

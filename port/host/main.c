/* main.c: the native Ikaruga's host: the NAOMI's RAM at its own addresses, the program image, the code pointers,
   then the game's main. See port/README-less notes in Makefile. */
#define _GNU_SOURCE
#include <errno.h>
#include <execinfo.h>
#include <signal.h>
#include <ucontext.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "host.h"
#include "sh4_fpu_host.h"
#ifdef IKA_MISTER
#include "../mister/mister_front.h"
#endif

#include "unpack.h"
#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
#ifndef IKA_MAIN_BIN
#define IKA_MAIN_BIN "../work/main.bin"
#endif

#define RAM_P1 0x8C000000u
#define RAM_P2 0xAC000000u
#define RAM_SIZE 0x02000000u
#define IMAGE_AT 0x8C020000u
#ifdef IKA_PROG_TEST
#define BSS_FROM 0x8C05EA48u       /* the test program: its image ends here (the Makefile's IKA_PROG=test) */
#else
#define BSS_FROM 0x8C120000u
#endif

extern struct ika_stub { const char *name; int hits; } ika_stubs[];
extern const int ika_stub_count;
extern const struct { unsigned addr; void *fn; } ika_reloc[];
extern const int ika_reloc_count;
extern const struct { unsigned addr, size; } ika_zero[];
extern void ika_game_main(void);

/* the unpacking's progress shown (the MiSTer's: mister_input.c, on the OSD); nothing here */
__attribute__((weak)) void ika_unpack_progress(uint32_t done_kb, uint32_t total_kb) { (void)done_kb; (void)total_kb; }

static int stub_seq;
static const char *last_stub = "(none)";

void ika_stub_hit(struct ika_stub *s)
{
    last_stub = s->name;
    if (s->hits++ == 0) fprintf(stderr, "stub %3d: %s\n", ++stub_seq, s->name);
}

static void on_signal(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
#ifdef __arm__
    unsigned long pc = uc->uc_mcontext.arm_pc, lr = uc->uc_mcontext.arm_lr;
#else
    unsigned long pc = (unsigned long)uc->uc_mcontext.gregs[REG_EIP], lr = 0;
#endif
#ifdef IKA_MISTER
    mister_log_direct();                    /* the report straight to the file: the process ends before a thread could */
#endif
    fprintf(stderr, "ika: signal %d at address %p, pc %08lx lr %08lx, frame %d, last stub hit: %s\n", sig, si->si_addr,
            pc, lr, ika_frame_count, last_stub);
    {   /* the calls that led here, as addresses (port/build_pc/ikaruga's names: `make -C port names ADDRS="..."`, or
           nm -n), so a crash seen once in play can be traced */
        void *bt[24];
        int n = backtrace(bt, 24), i;
        fprintf(stderr, "ika: the calls:");
        for (i = 0; i < n; i++) fprintf(stderr, " %08lx", (unsigned long)(uintptr_t)bt[i]);
        fprintf(stderr, "\n");
    }
    _exit(sig == SIGALRM ? 3 : 2);
}

/* IKA_PROF=file: a SIGPROF sampler (1000 Hz of CPU time) writing each sample's pc, and whether it was on the game's
   thread (m) or another (t), to the file at exit; resolve with `nm -n build_pc/ikaruga` (tools: any histogram) */
#include <sys/time.h>
#include <sys/syscall.h>
#define PROF_MAX (1u << 20)
static unsigned long *prof_pc, *prof_lr;
static unsigned *prof_frame;            /* the frame each sample was taken in */
extern int ika_frame_count;
static unsigned char *prof_main;
static volatile unsigned prof_n;
static pid_t prof_pid;
static void on_prof(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    (void)sig; (void)si;
    if (prof_n < PROF_MAX) {
#ifdef __arm__
        prof_pc[prof_n] = uc->uc_mcontext.arm_pc;
        prof_lr[prof_n] = uc->uc_mcontext.arm_lr;
#else
        prof_pc[prof_n] = (unsigned long)uc->uc_mcontext.gregs[REG_EIP];
#endif
        prof_main[prof_n] = syscall(SYS_gettid) == prof_pid;
        if (prof_frame) prof_frame[prof_n] = (unsigned)ika_frame_count;
        prof_n++;
    }
}
static void prof_dump(void)
{
    FILE *f = fopen(getenv("IKA_PROF"), "w");
    unsigned i;
    if (!f) return;
    for (i = 0; i < prof_n; i++) fprintf(f, "%c %08lx %08lx %u\n", prof_main[i] ? 'm' : 't', prof_pc[i], prof_lr[i], prof_frame[i]);
    fclose(f);
}
/* SIGUSR1: the samples so far written (the MiSTer's game is ended by a kill, which skips atexit) */
/* IKA_PROF_WALL=1 with IKA_PROF: the game's thread sampled by the clock instead (a helper thread signals it every
   millisecond), so the time it spends blocked (in the GPU's driver, a file read, a wait) is counted too; each sample
   also has the frame number and the first four words on the stack that point into the program's text */
#include <pthread.h>
extern int ika_frame_count;
extern char __executable_start[], etext[];
static int prof_wall;
static uint32_t *prof_extra;            /* 5 a sample: the frame, four stack words */
static pthread_t prof_main_thread;
static void on_prof_wall(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    unsigned i = prof_n, k = 0;
    (void)sig; (void)si;
    if (i >= PROF_MAX) return;
#ifdef __arm__
    prof_pc[i] = uc->uc_mcontext.arm_pc;
    prof_lr[i] = uc->uc_mcontext.arm_lr;
    {
        uint32_t *sp = (uint32_t *)uc->uc_mcontext.arm_sp, *e = sp + 1024;
        for (; sp < e && k < 4; sp++)
            if (*sp >= (uint32_t)(uintptr_t)__executable_start && *sp < (uint32_t)(uintptr_t)etext) prof_extra[i * 5 + 1 + k++] = *sp;
    }
#else
    prof_pc[i] = (unsigned long)uc->uc_mcontext.gregs[REG_EIP];
#endif
    prof_extra[i * 5] = (uint32_t)ika_frame_count;
    prof_main[i] = 1;
    prof_n = i + 1;
}
static void *prof_ticker(void *arg)
{
    struct timespec ts = { 0, 1000000 };
    (void)arg;
    for (;;) { nanosleep(&ts, 0); pthread_kill(prof_main_thread, SIGPROF); }
    return 0;
}
static void prof_dump_wall(void)
{
    FILE *f = fopen(getenv("IKA_PROF"), "w");
    unsigned i;
    if (!f) return;
    for (i = 0; i < prof_n; i++)
        fprintf(f, "%u %08lx %08lx %08x %08x %08x %08x\n", prof_extra[i * 5], prof_pc[i], prof_lr[i], prof_extra[i * 5 + 1],
                prof_extra[i * 5 + 2], prof_extra[i * 5 + 3], prof_extra[i * 5 + 4]);
    fclose(f);
}
static void on_prof_dump(int sig) { (void)sig; if (prof_wall) prof_dump_wall(); else prof_dump(); }
static void prof_start(void)
{
    struct sigaction sa;
    struct itimerval it = { { 0, 1000 }, { 0, 1000 } };
    prof_pc = malloc(PROF_MAX * sizeof *prof_pc), prof_lr = calloc(PROF_MAX, sizeof *prof_lr), prof_main = malloc(PROF_MAX);
    prof_frame = calloc(PROF_MAX, sizeof *prof_frame);
    prof_pid = getpid();
    prof_wall = getenv("IKA_PROF_WALL") && atoi(getenv("IKA_PROF_WALL"));
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = prof_wall ? on_prof_wall : on_prof;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGPROF, &sa, 0);
    signal(SIGUSR1, on_prof_dump);
    if (prof_wall) {
        pthread_t t;
        prof_extra = calloc((size_t)PROF_MAX * 5, sizeof *prof_extra);
        prof_main_thread = pthread_self();
        atexit(prof_dump_wall);
        if (pthread_create(&t, 0, prof_ticker, 0) == 0) pthread_detach(t);
        return;
    }
    atexit(prof_dump);
    setitimer(ITIMER_PROF, &it, 0);
}
/* IKA_PROF_LATE=file: the sampler started while the game runs, by SIGUSR2 (the MiSTer's launcher sets it, so a game
   being played can be measured without being started again); SIGUSR2 again empties the samples, SIGUSR1 writes them.
   The signal only asks: the start (it allocates) is made between two frames (ika_prof_poll, from njWaitVBlank) */
static volatile sig_atomic_t prof_want;
static int prof_late_on;
static void on_prof_want(int sig) { (void)sig; prof_want = 1; }
void ika_prof_poll(void)
{
    if (!prof_want) return;
    prof_want = 0;
    if (!prof_late_on) {
        prof_late_on = 1;
        setenv("IKA_PROF", getenv("IKA_PROF_LATE"), 1);
        prof_start();
        fprintf(stderr, "ika: the sampler started at frame %d (SIGUSR2; SIGUSR1 writes %s)\n", ika_frame_count, getenv("IKA_PROF"));
    } else {
        prof_n = 0;
        fprintf(stderr, "ika: the sampler's samples emptied at frame %d\n", ika_frame_count);
    }
}

static int map_ram(void)
{
    int fd = memfd_create("naomi-ram", 0);
    if (fd < 0 || ftruncate(fd, RAM_SIZE) < 0) { perror("memfd"); return -1; }
    void *a = mmap((void *)RAM_P1, RAM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED_NOREPLACE, fd, 0);
    void *b = mmap((void *)RAM_P2, RAM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED_NOREPLACE, fd, 0);
    if (a != (void *)RAM_P1 || b != (void *)RAM_P2) {
        fprintf(stderr, "ika: fixed mapping failed (P1 %p, P2 %p): %s\n", a, b, strerror(errno));
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *bin = getenv("IKA_MAIN_BIN") ? getenv("IKA_MAIN_BIN") : IKA_MAIN_BIN;
    const char *fr = getenv("IKA_FRAMES");
    struct sigaction sa;
    FILE *f;
    int i;
    size_t n;

    {   /* the game's data made from the arcade's GD-ROM (host/unpack.c) when main.bin is not there and IKA_ROM_DIR
           names the folder with the disc's dump (gdl-0010.chd and its PIC): the first start. `ikaruga --unpack ROMDIR
           DATADIR` does only that. The game ends with unpack.h's code when it cannot (the MiSTer's wrapper says why) */
        extern void ika_unpack_progress(uint32_t done_kb, uint32_t total_kb);
        if (argc == 4 && strcmp(argv[1], "--unpack") == 0) {
            char mb[1024], dd[1024];
            snprintf(mb, sizeof mb, "%s/main.bin", argv[3]);
            snprintf(dd, sizeof dd, "%s/romfs", argv[3]);
            return ika_unpack(argv[2], mb, dd, NULL);
        }
        if (access(bin, R_OK) != 0 && getenv("IKA_ROM_DIR") != NULL) {
            char dd[1024];
            const char *disc = getenv("IKA_DISC");
            int code;
            if (disc == NULL) {
                const char *slash = strrchr(bin, '/');
                snprintf(dd, sizeof dd, "%.*s/romfs", slash != NULL ? (int)(slash - bin) : 1, slash != NULL ? bin : ".");
                disc = dd;
            }
            fprintf(stderr, "ika: no %s: the data is made from the GD-ROM in %s\n", bin, getenv("IKA_ROM_DIR"));
            code = ika_unpack(getenv("IKA_ROM_DIR"), bin, disc, ika_unpack_progress);
            if (code != 0) return code;
        }
        {   /* IKA_TEST_BIN (the launcher's: test.bin beside main.bin) not there, from data unpacked before the test
               program was: made from the GD-ROM if it is still there */
            const char *tb = getenv("IKA_TEST_BIN");
            if (tb != NULL && access(tb, R_OK) != 0 && getenv("IKA_ROM_DIR") != NULL) {
                char mb[1024];
                const char *slash = strrchr(tb, '/');
                snprintf(mb, sizeof mb, "%.*smain.bin", slash != NULL ? (int)(slash - tb + 1) : 0, tb);
                ika_unpack_test(getenv("IKA_ROM_DIR"), mb);
            }
        }
    }
    ika_fpu_init();         /* the game's FPSCR is 0x00040000: nearest, denormals flushed */
    { extern int ika_fpu_plain; ika_fpu_plain = getenv("IKA_FPU_PLAIN") && atoi(getenv("IKA_FPU_PLAIN")) != 0;
      if (ika_fpu_plain) fprintf(stderr, "ika: IKA_FPU_PLAIN: FIPR, FTRV, FSRRA as plain float maths (a measurement: not the SH-4's bits)\n"); }
    {   /* the drawing's vertex maths (match/include/nj_cnk.h): the host's own on the MiSTer unless IKA_DRAW_EXACT=1 */
        extern int ika_draw_plain;
        extern void ika_fsca_build(void);
        const char *x = getenv("IKA_DRAW_EXACT");
#ifdef IKA_MISTER
        ika_draw_plain = !(x && atoi(x) != 0);
#else
        ika_draw_plain = x && atoi(x) == 0;
#endif
        fprintf(stderr, "ika: the drawing's vertex maths %s\n", ika_draw_plain ? "the host's own (IKA_DRAW_EXACT=1: the SH-4's bits)"
                                                                               : "the SH-4's bits");
        ika_fsca_build();
    }
    {   /* the Easy models' back faces (match/include/nj_cnk.h): left out on the MiSTer unless IKA_DRAW_CULL=0 */
        extern int ika_draw_cull;
        const char *x = getenv("IKA_DRAW_CULL");
#ifdef IKA_MISTER
        ika_draw_cull = x ? atoi(x) : 1;
#else
        ika_draw_cull = x ? atoi(x) : 0;
#endif
        /* (2: only the chunks that are neither two-sided nor use alpha go through the port's writer, as it was
           before the others did, their facings all kept) */
        if (ika_draw_cull) fprintf(stderr, "ika: the Easy models' triangles that face away are not drawn (IKA_DRAW_CULL=0: all)\n");
    }
    {   /* IKA_NODRAW=1: nothing rasterised (the renderer drops every strip it is given): a run for its counts and its
           strips' sums (IKA_STRIPSUM, host/ta.c), several times quicker than one that draws */
        extern int rd_discard;
        if (getenv("IKA_NODRAW") && atoi(getenv("IKA_NODRAW")) != 0) rd_discard = 1;
    }
    {   /* the matrix maths while the draw routines run (match/src/nj_matrix.c): the host's own with the drawing's vertex
           maths, unless IKA_DRAW_MATRIX says (0: the SH-4's bits, 1: the host's). And the Easy strips' corners handed
           straight to the TA's decoder (match/src/nj_cnk_strip.c, host/ta.c) with the back faces' test, unless
           IKA_EASY_DIRECT=0 */
        extern int ika_draw_plain, ika_draw_matrix, ika_draw_cull, ika_easy_direct;
        const char *x = getenv("IKA_DRAW_MATRIX"), *y = getenv("IKA_EASY_DIRECT");
        ika_draw_matrix = x ? atoi(x) != 0 : ika_draw_plain;
        ika_easy_direct = y ? atoi(y) != 0 : ika_draw_cull;
        if (ika_draw_matrix) fprintf(stderr, "ika: the draw routines' matrix maths the host's own (IKA_DRAW_MATRIX=0: the SH-4's bits)\n");
    }
    ika_frame_limit = fr ? atoi(fr) : 60;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_signal;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, 0);
    sigaction(SIGBUS, &sa, 0);
    sigaction(SIGILL, &sa, 0);
    sigaction(SIGFPE, &sa, 0);
    sigaction(SIGALRM, &sa, 0);
    if (getenv("IKA_PROF")) prof_start();
    else if (getenv("IKA_PROF_LATE")) signal(SIGUSR2, on_prof_want), signal(SIGUSR1, SIG_IGN);
    alarm(getenv("IKA_TIMEOUT") ? atoi(getenv("IKA_TIMEOUT")) : 30);

    if (map_ram() < 0 || ika_regs_map() < 0 || ika_aica_map() < 0 || ika_backup_map() < 0 || ika_board_map() < 0) return 1;
    fprintf(stderr, "ika: RAM mapped at %08X and %08X\n", RAM_P1, RAM_P2);
    f = fopen(bin, "rb");
    if (!f) { perror(bin); return 1; }
    n = fread((void *)IMAGE_AT, 1, 0x1000000, f);
    fclose(f);
    fprintf(stderr, "ika: image %s: %zu bytes at %08X\n", bin, n, IMAGE_AT);
    memset((void *)BSS_FROM, 0, RAM_P1 + RAM_SIZE - BSS_FROM);      /* the start-up's bss clear */
    for (i = 0; ika_zero[i].size; i++) memset((void *)(uintptr_t)ika_zero[i].addr, 0, ika_zero[i].size);
    for (i = 0; i < ika_reloc_count; i++) *(void **)(uintptr_t)ika_reloc[i].addr = ika_reloc[i].fn;
    fprintf(stderr, "ika: %d code pointers relocated, %d stubs, frames %d\n", ika_reloc_count, ika_stub_count,
            ika_frame_limit);
    ika_bios_init();
#ifdef IKA_MISTER
    if (!mister_init()) return 1;      /* the Pinedra core's picture, the sound, the controls (port/mister) */
#endif
    if (getenv("IKA_SNDTEST")) return ika_snd_selftest();
    if (getenv("IKA_KMTEST")) { extern void ika_kamui_test(void); ika_kamui_test(); }
#ifdef IKA_PROG_TEST
    else { extern void tm_loop(void); tm_loop(); }      /* the test program's main (match_test/src/tm_loop.c) */
#else
    else ika_game_main();
#endif
    ika_snd_close();
#ifdef IKA_MISTER
    mister_exit();
#endif
    fprintf(stderr, "ika: the game's main returned, after %d frames\n", ika_frame_count);
    return 0;
}

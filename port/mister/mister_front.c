/*
 * mister_front.c  The native Ikaruga's MiSTer start-up and quit: the core's picture, the sound and the controls
 * (mister_pinedra.c, mister_audio.c, mister_input.c) brought up before the game's main, and SIGTERM (the launcher's
 * restart) and the Start-and-Coin quit ending the run at a frame's end. The game's logs go to stderr, which the
 * launcher sends to games/ikaruga/logs/last-run.log.
 */

#define _GNU_SOURCE
#include <signal.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <sched.h>
#include <errno.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <unistd.h>

#include "mister_front.h"

static volatile sig_atomic_t stop_req;
static int gl_up;

/* the stall watchdog: the step the game is in (the front end's calls into Pinedra's GL and MrAudio mark theirs, the
   rest is the game's own frame), and a thread that, when the frame count has not moved for 3 s, logs that step once
   (and again if it changes): a thread blocked in a driver cannot be interrupted, but this one still reports where.
   It also keeps the MiSTer answering. The game's thread is SCHED_FIFO (game_priority) and the MiSTer keeps everything
   but its own main loop on CPU 0: a game thread that never waits takes that CPU from every ordinary task for good (no
   SSH log-in gets as far as its key exchange; it happened after a benchmark's kill, the MiSTer deaf until its power
   was cycled). So the watchdog runs above the game's thread, and when there has been no new frame for 10 s it takes
   the game's thread's real-time priority away (given back when frames come again); a stop asked for (SIGTERM,
   Start and Coin) makes it an ordinary thread at once, and if the run has not ended in 25 s it is ended here. */
volatile const char *mister_phase = "start-up";
extern int ika_frame_count;
static pid_t game_tid;                  /* the game's thread, and its SCHED_FIFO priority (0: an ordinary thread) */
static int game_fifo;
static void game_demote(void) {
    struct sched_param sp;
    memset(&sp, 0, sizeof sp);
    if (game_tid) sched_setscheduler(game_tid, SCHED_OTHER, &sp);
}
void ika_backup_final(void);        /* host/backup.c: the saves written, if they changed */

static void *watchdog(void *arg) {
    int last_frame = -1, still = 0, demoted = 0, stopping = 0;
    const char *told = 0;
    (void)arg;
    for (;;) {
        sleep(1);
        if (stop_req && stopping == 0) {
            ika_backup_final();             /* the saves as the stop is asked for, whatever the game's thread is in */
        }
        if (stop_req && ++stopping >= 2) {
            game_demote();                  /* (the run's end may write a profile to the card: slow, not stuck) */
            /* (IKA_STOP_SECS=n another limit: a profile-recording build writes 500 files to the card at its end) */
            if (stopping >= (getenv("IKA_STOP_SECS") != NULL ? atoi(getenv("IKA_STOP_SECS")) : 25)) {
                fprintf(stderr, "watchdog: the stop asked for %d s ago has not ended the run (in: %s): ended here\n", stopping,
                        (const char *)mister_phase);
                usleep(200000);
                _exit(5);
            }
        }
        if (ika_frame_count != last_frame) {
            last_frame = ika_frame_count; still = 0; told = 0;
            if (demoted && game_fifo > 0) {
                struct sched_param sp;
                memset(&sp, 0, sizeof sp);
                sp.sched_priority = game_fifo;
                sched_setscheduler(game_tid, SCHED_FIFO | SCHED_RESET_ON_FORK, &sp);
                fprintf(stderr, "watchdog: frames again at frame %d: the game's thread SCHED_FIFO again\n", last_frame);
            }
            demoted = 0;
            continue;
        }
        if (++still >= 3 && told != mister_phase) {
            told = (const char *)mister_phase;
            fprintf(stderr, "watchdog: no new frame for %d s at frame %d, in: %s\n", still, last_frame, told);
        }
        if (still >= 10 && !demoted && game_fifo > 0) {
            game_demote();
            demoted = 1;
            fprintf(stderr, "watchdog: no new frame for %d s: the game's thread an ordinary one until frames come again\n", still);
        }
    }
    return 0;
}

/* the logs written off the game's thread: the SD card (/media/fat) is mounted sync, so each write waits for the card
   (tens of ms: a late frame's line in the frame-time log made the next frame late, and so on). A pipe takes the
   writes at once; a thread copies them to the file. mister_async_fd(fd): the pipe's end that stands for fd */
static void *drain(void *arg) {
    int *fds = arg;
    char buf[4096];
    for (;;) {
        ssize_t n = read(fds[0], buf, sizeof buf), o = 0;
        if (n <= 0) break;
        while (o < n) {
            ssize_t w = write(fds[1], buf + o, (size_t)(n - o));
            if (w <= 0) break;
            o += w;
        }
    }
    return 0;
}
int mister_async_fd(int fd) {
    int p[2], *fds;
    pthread_t t;
    if (pipe2(p, O_CLOEXEC) < 0) return -1;
    fcntl(p[1], F_SETPIPE_SZ, 1 << 20);
    fds = malloc(2 * sizeof *fds);
    fds[0] = p[0], fds[1] = fd;
    if (pthread_create(&t, 0, drain, fds) != 0) { close(p[0]); close(p[1]); free(fds); return -1; }
    pthread_detach(t);
    return p[1];
}
/* stderr through its pipe; mister_log_direct() puts it straight on the file again, what is still in the pipe written
   first (a crash's report, the exit) */
static int log_real = -1, log_pipe_r = -1;
static void log_async(void) {
    int p[2], *fds;
    pthread_t t;
    if ((log_real = dup(2)) < 0 || pipe2(p, O_CLOEXEC) < 0) return;
    fcntl(p[1], F_SETPIPE_SZ, 1 << 20);
    fds = malloc(2 * sizeof *fds);
    fds[0] = p[0], fds[1] = log_real;
    if (pthread_create(&t, 0, drain, fds) != 0) { close(p[0]); close(p[1]); return; }
    pthread_detach(t);
    log_pipe_r = p[0];
    dup2(p[1], 2);
    close(p[1]);
}
void mister_log_direct(void) {
    char buf[4096];
    ssize_t n;
    if (log_real < 0 || log_pipe_r < 0) return;
    dup2(log_real, 2);                      /* the pipe's last writer gone: the drain sees its end */
    fcntl(log_pipe_r, F_SETFL, O_NONBLOCK);
    while ((n = read(log_pipe_r, buf, sizeof buf)) > 0) {
        ssize_t o = 0, w;
        while (o < n && (w = write(log_real, buf + o, (size_t)(n - o))) > 0) o += w;
    }
    usleep(20000);                          /* what the drain thread had already taken, written */
    log_pipe_r = -1;
}

uint64_t mister_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

static void on_stop(int sig) {
    (void)sig;
    stop_req = 1;
}

int mister_quit_requested(void);

#ifndef SCHED_RESET_ON_FORK
#define SCHED_RESET_ON_FORK 0x40000000
#endif
/* The game's thread runs SCHED_FIFO at priority 10 (IKA_GAME_FIFO=P another, 0 none), as gibletto's CvS2 and MvC2 do
   on the MiSTer (his main_mister.c: it halved his frames over 18 ms): no ordinary task takes CPU 0 from it while it
   runs; the kernel's real-time limit still leaves the others 5% of each second, and they have CPU 1. The threads it
   starts after are ordinary ones (SCHED_RESET_ON_FORK). Not when the wrapper's pad loop can run on CPU 0 only (the
   pads would go unread while the game never waits): MiSTer_IKARUGA keeps itself on CPU 1. Without FIFO, nice -10
   (IKA_GAME_NICE=N another). */
static pthread_t watchdog_thread;
static int watchdog_on;
static void game_priority(void) {
    const char *fifo = getenv("IKA_GAME_FIFO"), *nice = getenv("IKA_GAME_NICE");
    int p = fifo != NULL ? atoi(fifo) : 10;
    cpu_set_t on;
    game_tid = (pid_t)syscall(SYS_gettid);
    if (getenv("IKA_GAMECPU") != NULL) {    /* the game's thread on that CPU only (a measurement with IKA_GLTHREAD) */
        cpu_set_t one;
        CPU_ZERO(&one);
        CPU_SET(atoi(getenv("IKA_GAMECPU")), &one);
        fprintf(stderr, "game thread: on CPU %d only: %s\n", atoi(getenv("IKA_GAMECPU")),
                sched_setaffinity(0, sizeof one, &one) == 0 ? "done" : strerror(errno));
    }
    if (p > 0 && sched_getaffinity(getppid(), sizeof on, &on) == 0 && CPU_ISSET(0, &on) && !CPU_ISSET(1, &on)) {
        fprintf(stderr, "game thread: not SCHED_FIFO: the wrapper's pads are read on CPU 0 only\n");
        p = 0;
    }
    if (p > 0) {
        struct sched_param sp;
        memset(&sp, 0, sizeof sp);
        sp.sched_priority = p;
        if (sched_setscheduler(0, SCHED_FIFO | SCHED_RESET_ON_FORK, &sp) == 0) {
            struct sched_param wp;
            fprintf(stderr, "game thread: SCHED_FIFO %d\n", p);
            game_fifo = p;
            /* the watchdog above it, so a game thread that never waits can still be seen to (it sleeps a second at a
               time and does next to nothing) */
            memset(&wp, 0, sizeof wp);
            wp.sched_priority = p + 5;
            if (watchdog_on && pthread_setschedparam(watchdog_thread, SCHED_FIFO, &wp) != 0)
                fprintf(stderr, "watchdog: not above the game's thread (%s)\n", strerror(errno));
            return;
        }
        fprintf(stderr, "game thread: SCHED_FIFO %d: %s\n", p, strerror(errno));
    }
    p = nice != NULL ? atoi(nice) : -10;
    if (setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), p) != 0)
        fprintf(stderr, "game thread: nice %d: %s\n", p, strerror(errno));
    else fprintf(stderr, "game thread: nice %d\n", p);
}

/* the picture first (a run without a core stops here), then the sound (a run without /dev/MrAudio is silent, and
   its game then runs as fast as the game can) */
int mister_init(void) {
    log_async();
    signal(SIGTERM, on_stop);
    if (pthread_create(&watchdog_thread, 0, watchdog, 0) == 0) { pthread_detach(watchdog_thread); watchdog_on = 1; }
    signal(SIGINT, on_stop);
    if (!mister_gl_init()) {
        fprintf(stderr, "no Pinedra GPU core to draw on\n");
        return 0;
    }
    gl_up = 1;
    mister_audio_open();
    atexit(mister_exit);                /* the sound and the GL closed however the run ends */
    game_priority();                    /* after the driver's own threads were made (they keep their nice -10) */
    return 1;
}

void mister_exit(void) {
    game_demote();                      /* the run's end is no real-time work (and must not hold CPU 0 if it stalls) */
    ika_backup_final();                 /* the saves first: what follows may not come back (host/backup.c) */
    mister_audio_close();
    mister_log_direct();
    if (gl_up) {
        mister_gl_exit();
        gl_up = 0;
    }
}

/* the frame's end: a quit requested by the controls or the launcher */
int mister_quit_pending(void) {
    return stop_req || mister_quit_requested();
}

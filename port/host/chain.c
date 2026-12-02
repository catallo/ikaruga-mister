/* chain.c: Shinobi's interrupt chains (syChainAddHandler, syChainDeleteHandler): a library registers a routine on an
   event's chain (0x900: the vertical blank, where Sega's sound library puts sdSysVsyncServer, priority 0x60), and on
   the board the event's interrupt calls each in its priority order. Here the port fires a chain itself: the vertical
   blank's from njWaitVBlank (ika_chain_fire(0x900) each frame). A chain the port does not fire yet is reported the
   first time a routine is put on it. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAXH 32
typedef struct {
    int used;
    uint32_t event, prio;
    void (*func)(void *);
    void *arg;
} Handler;
static Handler h[MAXH];

/* the chains the port fires */
static int fired(uint32_t event) { return event == 0x900; }

/* returns the handle (an index + 1), 0 when there is no room */
uint32_t syChainAddHandler(uint32_t event, void (*func)(void *), uint32_t prio, void *arg)
{
    int i;
    for (i = 0; i < MAXH; i++)
        if (!h[i].used) {
            h[i].used = 1; h[i].event = event; h[i].prio = prio; h[i].func = func; h[i].arg = arg;
            if (!fired(event)) fprintf(stderr, "ika: chain %#x: a handler added; the port does not fire this chain yet\n", (unsigned)event);
            return (uint32_t)(i + 1);
        }
    fprintf(stderr, "ika: chain: no room for a handler on %#x\n", (unsigned)event);
    return 0;
}

int syChainDeleteHandler(uint32_t handle)
{
    if (handle >= 1 && handle <= MAXH) h[handle - 1].used = 0;
    return 0;
}

/* the event's handlers, the lowest priority number first (the order Shinobi keeps them in: to confirm) */
void ika_chain_fire(uint32_t event)
{
    int done[MAXH] = { 0 }, n, i, best;
    for (n = 0; n < MAXH; n++) {
        best = -1;
        for (i = 0; i < MAXH; i++)
            if (h[i].used && !done[i] && h[i].event == event && (best < 0 || h[i].prio < h[best].prio)) best = i;
        if (best < 0) break;
        done[best] = 1;
        h[best].func(h[best].arg);
    }
}

/* the vertical blank as an interrupt: fired each frame by njWaitVBlank, and also from the timer (syTmrGetCount, which
   the libraries' busy waits read) whenever a frame's time (1/59.94 s) has passed since the last one, so a wait in the
   middle of a frame sees the interrupt come as on the board */
static uint64_t vbl_last_ns;
void ika_vblank(uint64_t now_ns)
{
    vbl_last_ns = now_ns;
    ika_chain_fire(0x900);
}

/* A timer-raised vertical blank is an interrupt like the board's: while the library holds the mask up (SR's IMASK 15,
   the SD_IMASK_MAX / SD2_IMASK_MAX sections of the sound library: its DMA set-up, its memory block tables) it is held
   and delivered when the mask comes down (ika_vblank_unmasked, from set_imask). Running the chain inside such a section
   ran the sound server between a DMA's set-up and its start, and whether a wait then finished depended on where the
   16.7 ms tick fell: the MiSTer's hang at start-up. IKA_VBL_TIMER_US (a test) sets the tick's period. */
static int vbl_in, vbl_held;
int get_imask(void);                                    /* lib.c */
static uint64_t vbl_period_ns(void)
{
    static uint64_t p;
    if (!p) p = getenv("IKA_VBL_TIMER_US") ? (uint64_t)atol(getenv("IKA_VBL_TIMER_US")) * 1000u : 16683333u;
    return p;                                           /* 1001/60000 s */
}
static uint64_t vbl_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}
static void vbl_fire(uint64_t now_ns)
{
    vbl_held = 0;
    vbl_in = 1;
    ika_vblank(now_ns);
    vbl_in = 0;
}
void ika_vblank_if_due(uint64_t now_ns)
{
    if (vbl_in) return;
    if (vbl_last_ns == 0) vbl_last_ns = now_ns;
    if (!vbl_held && now_ns - vbl_last_ns < vbl_period_ns()) return;
    if (get_imask() >= 15) {                            /* masked: the interrupt waits */
        vbl_held = 1;
        return;
    }
    vbl_fire(now_ns);
}
/* the mask came down (set_imask): a vertical blank held while it was up is delivered now */
void ika_vblank_unmasked(void)
{
    if (vbl_held && !vbl_in && get_imask() < 15) vbl_fire(vbl_now());
}

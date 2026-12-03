/* video.c: the frame's end. The TA decoder has filled rd's lists; draw them with rd_soft into 640x480, show them in
   an SDL window (the PC build, IKA_SDL), save the frames named by IKA_SHOT=n,m,... as shot_n.bmp (in IKA_SHOTDIR, or
   here), and pace to 59.94 Hz unless IKA_FPS=0 (IKA_FPS=n: n Hz). IKA_TESTPAT=1: the test pattern drawn into every
   render (kmRender); unset or 0: never. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../render/rd.h"
#include "ta.h"
#include "host.h"
#ifdef IKA_MISTER
#include "../mister/mister_front.h"
#include "../render/rd_gl1.h"
extern RD_GL1_STATS mister_gl_stats;     /* mister_pinedra.c: the last frame drawn's */
#include <unistd.h>
#endif
#ifdef IKA_SDL
#include <SDL.h>
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static int sdl_failed;
/* the picture shown turned 0/90/180/270 degrees clockwise (IKA_ROTATE, F10), at presentation only: the game draws
   for a monitor on its side; shots are the unturned frame */
static int rot = -1;
#endif

static uint32_t frame[RD_WIDTH * RD_HEIGHT];
int ika_exit_code;                  /* not 0: the run is to end with it (20: the Test switch, for the MiSTer's wrapper) */
unsigned ika_video_renders;

static void put32(unsigned char *p, uint32_t v) { p[0] = v & 0xFF, p[1] = v >> 8 & 0xFF, p[2] = v >> 16 & 0xFF, p[3] = v >> 24; }

/* the same BMP (BITMAPV4HEADER, top row last) as CvS2's shots */
static void save_bmp(const char *name, const uint32_t *argb, int w, int h)
{
    unsigned char hd[122];
    FILE *f = fopen(name, "wb");
    int y;
    if (!f) { perror(name); return; }
    memset(hd, 0, sizeof hd);
    hd[0] = 'B', hd[1] = 'M';
    put32(hd + 2, sizeof hd + (uint32_t)(w * h * 4));
    put32(hd + 10, sizeof hd);
    put32(hd + 14, 108);
    put32(hd + 18, (uint32_t)w);
    put32(hd + 22, (uint32_t)h);
    hd[26] = 1, hd[28] = 32, hd[30] = 3;
    put32(hd + 34, (uint32_t)(w * h * 4));
    put32(hd + 54, 0x00FF0000), put32(hd + 58, 0x0000FF00), put32(hd + 62, 0x000000FF), put32(hd + 66, 0xFF000000);
    put32(hd + 70, 0x57696E20);
    fwrite(hd, sizeof hd, 1, f);
    for (y = h - 1; y >= 0; y--) fwrite(&argb[(size_t)y * w], (size_t)w * 4, 1, f);
    fclose(f);
}

static int shot_wanted(unsigned n)
{
    const char *list = getenv("IKA_SHOT");
    char want[16];
    if (!list) return 0;
    snprintf(want, sizeof want, "%u", n);
    for (;;) {
        size_t len = strcspn(list, ",");
        if (len == strlen(want) && strncmp(list, want, len) == 0) return 1;
        if (list[len] == 0) return 0;
        list += len + 1;
    }
}

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

/* IKA_STATS=n: each part's time (ms, mean and worst over n frames) every n frames, and each frame whose work (all but
   the pacing wait) went over the 16.68 ms budget, with its parts. Parts: step (the game's own C, kmRender's draw
   apart), render (rd_end_frame), snd (ika_snd_frame), pres (events, texture upload, present), wait (the pacing). */
enum { ST_STEP, ST_REND, ST_SND, ST_PRES, ST_WAIT, ST_N };
static const char *st_name[ST_N] = { "step", "render", "snd", "pres", "wait" };
static int st_every = -1;
static int st_print;            /* IKA_STATS: to stderr too */
static FILE *st_log;            /* the session's perf_<time>.log */
#define ST_OUT(...) do { if (st_log) fprintf(st_log, __VA_ARGS__); if (st_print) fprintf(stderr, __VA_ARGS__); } while (0)
static double st_cur[ST_N], st_sum[ST_N], st_max[ST_N];
static int st_frames, st_late, st_total_late, st_total;
static uint64_t st_last_end;
static double st_worst_work;
static uint64_t st_mark;
static uint64_t now_ns(void);
void ika_stat_mark(void) { if (st_every > 0) st_mark = now_ns(); }
void ika_stat_part(int part) { if (st_every > 0) { uint64_t t = now_ns(); st_cur[part] += (t - st_mark) / 1e6; st_mark = t; } }
static void stat_part(int part) { ika_stat_part(part); }
/* the frame's end (after the pacing wait): the step is the time since the last frame's end less what was timed */
#define ST_PERIOD_MS (858.0 * 525.0 / 27000.0)   /* the display's period: 59.94 Hz, 16.683 ms */
extern uint64_t ika_pump_ns;                 /* snd_host.c: the sound library's waits this frame */
extern unsigned ika_pump_calls, ika_pump_samples;
extern uint64_t ika_snd_settle_ns;           /* snd_host.c: the game waiting for the sound's thread */
extern uint32_t ika_snd_job_cpu_us, ika_snd_job_wall_us, ika_snd_job_samples;   /* and what a frame's sound took */
static uint64_t thread_cpu_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}
void ika_stat_frame_end(int index)
{
    static uint64_t cpu_last;
    uint64_t cpu_now = thread_cpu_ns();
    double cpu_ms = cpu_last ? (cpu_now - cpu_last) / 1e6 : 0;
    uint64_t t;
    double total, work, other = 0;
    int i;
    /* always on: every late frame and a summary each 3600 frames go to perf_<time>.log in IKA_SHOTDIR (a session's
       measure, kept for every playthrough); IKA_STATS=n also prints them, a summary every n frames */
    if (st_every < 0) {
        const char *e = getenv("IKA_STATS"), *dir = getenv("IKA_SHOTDIR");
        char name[300];
        st_print = e && atoi(e) > 0;
        st_every = st_print ? atoi(e) : 3600;
        snprintf(name, sizeof name, "%s%sperf_%ld.log", dir ? dir : "", dir ? "/" : "", (long)time(0));
        if (dir && !(getenv("IKA_FPS") && atoi(getenv("IKA_FPS")) == 0)) st_log = fopen(name, "w");
        if (st_log) setvbuf(st_log, 0, _IOLBF, 0);
#ifdef IKA_MISTER
        if (st_log) {       /* the SD card is mounted sync: the lines written by a thread (mister_front.c) */
            extern int mister_async_fd(int fd);
            int real = dup(fileno(st_log)), w = real >= 0 ? mister_async_fd(real) : -1;
            if (w >= 0) { dup2(w, fileno(st_log)); close(w); }
        }
#endif
    }
    if (st_every <= 0) return;
    t = now_ns();
    if (st_last_end) {
        total = (t - st_last_end) / 1e6;
        for (i = ST_REND; i < ST_N; i++) other += st_cur[i];
        st_cur[ST_STEP] = total - other;
        work = total - st_cur[ST_WAIT];
        st_total++;
        /* late: a vertical blank missed, the frame's whole time (end to end) over one and a half of the display's
           period (59.94 Hz). The work alone is no test where the swap waits for the blank (the MiSTer's core: that
           wait is in pres, so every frame on time came to one period and was counted late) */
        if (total > 1.5 * ST_PERIOD_MS) {
            int missed = (int)(total / ST_PERIOD_MS + 0.5) - 1;
            st_late++, st_total_late++;
            ST_OUT("ika: stats: frame %d LATE by %d vblank%s: %.2f ms (the game's thread's CPU %.2f ms), work %.2f ms (step %.2f render %.2f snd %.2f pres %.2f) "
                   "wait %.2f; scene %u, %u strips; sound waits %.2f ms, %u calls, %u samples; on the sound's thread %.2f ms; "
                   "a frame's sound: %.2f ms of CPU, %.2f ms by the clock, %u samples\n",
                   index, missed < 1 ? 1 : missed, missed > 1 ? "s" : "", total, cpu_ms, work,
                   st_cur[ST_STEP], st_cur[ST_REND], st_cur[ST_SND], st_cur[ST_PRES], st_cur[ST_WAIT],
                   (unsigned)*(volatile uint32_t *)0x8C174E24, ika_ta_stat_last_render_strips, ika_pump_ns / 1e6,
                   ika_pump_calls, ika_pump_samples, ika_snd_settle_ns / 1e6,
                   ika_snd_job_cpu_us / 1e3, ika_snd_job_wall_us / 1e3, ika_snd_job_samples);
#ifdef IKA_MISTER
            /* the last kmRender's GL: its lists put in order (drawing as it goes) and its last draws, both on the CPU's
               clock (a wait for the driver or the GPU is in them), its batches, vertices and texture uploads */
            {   /* what the frame put through the TA's decoder */
                extern unsigned ika_ta_stat_feeds, ika_ta_stat_headers, ika_ta_stat_qverts, ika_ta_stat_easy, ika_ta_stat_sprites;
                static unsigned was[5];
                unsigned now[5] = { ika_ta_stat_feeds, ika_ta_stat_headers, ika_ta_stat_qverts, ika_ta_stat_easy, ika_ta_stat_sprites };
                ST_OUT("ika: stats:   ta: since the last line %u blocks through the queue, %u headers, %u vertices through the queue "
                       "(%u sprites), %u corners straight in\n", now[0] - was[0], now[1] - was[1], now[2] - was[2],
                       now[4] - was[4], now[3] - was[3]);
                memcpy(was, now, sizeof was);
            }
            {
                extern uint32_t mister_gl_thr[4];
                if (mister_gl_thr[1])
                    ST_OUT("ika: stats:   gl thread: %.2f ms to its start, %.2f ms drawing, %.2f ms to the swap, %.2f ms in the swap\n",
                           mister_gl_thr[0] / 1e3, mister_gl_thr[1] / 1e3, mister_gl_thr[2] / 1e3, mister_gl_thr[3] / 1e3);
            }
            ST_OUT("ika: stats:   gl: build %.2f ms, draw %.2f ms, cpu %.2f ms; %d batches (%d solid), %d triangles, %d vertices, "
                   "%d uploads (%u KB), %d textures\n", mister_gl_stats.us_build / 1e3, mister_gl_stats.us_draw / 1e3,
                   mister_gl_stats.us_cpu / 1e3, mister_gl_stats.batches,
                   mister_gl_stats.solid,
                   mister_gl_stats.tris, mister_gl_stats.verts, mister_gl_stats.uploads, mister_gl_stats.upload_bytes / 1024,
                   mister_gl_stats.textures);
            ST_OUT("ika: stats:   gl lists: %d opaque, %d punch-through, %d translucent triangles; %d opaque runs (%d kept in "
                   "place); batches begun by: state %d, fog %d, offset %d, list %d, size %d; background %d\n", mister_gl_stats.list_tris[0],
                   mister_gl_stats.list_tris[1], mister_gl_stats.list_tris[2], mister_gl_stats.runs, mister_gl_stats.fixed_runs,
                   mister_gl_stats.brk_state, mister_gl_stats.brk_fog, mister_gl_stats.brk_off, mister_gl_stats.brk_list, mister_gl_stats.brk_full,
                   mister_gl_stats.bg_mode);
            ST_OUT("ika: stats:   gl order: %s; %d translucent triangles past 4096; %d corners reused; feed check: %d differ; "
                   "glow: %d triangles in %d draws; offsets lost to fog %d; strips %d (%d corners, %d a triangle at a time, %d cut-outs, %d direct); %d tiny triangles left out\n",
                   mister_gl_stats.ordered ? "the driver's" : "ours", mister_gl_stats.order_far, mister_gl_stats.reused,
                   mister_gl_stats.feed_bad, mister_gl_stats.glow_tris, mister_gl_stats.glow_draws, mister_gl_stats.offset_lost,
                   mister_gl_stats.strips, mister_gl_stats.corners, mister_gl_stats.slow_strips, mister_gl_stats.cutouts, mister_gl_stats.direct_strips, mister_gl_stats.tiny);
            if (mister_gl_stats.slow_strips)
                ST_OUT("ika: stats:   slow strips: %d far, %d bad 1/w, %d flat shaded, %d offset, %d other\n", mister_gl_stats.slow_why[0],
                       mister_gl_stats.slow_why[1], mister_gl_stats.slow_why[2], mister_gl_stats.slow_why[3], mister_gl_stats.slow_why[4]);
#endif
        }
        if (work > st_worst_work) st_worst_work = work;
        for (i = 0; i < ST_N; i++) { st_sum[i] += st_cur[i]; if (st_cur[i] > st_max[i]) st_max[i] = st_cur[i]; }
        st_frames++;
    }
    st_last_end = t;
    cpu_last = cpu_now;
    memset(st_cur, 0, sizeof st_cur);
    ika_pump_ns = 0, ika_pump_calls = ika_pump_samples = 0, ika_snd_settle_ns = 0;
    if (st_frames >= st_every) {
        ST_OUT("ika: stats: frames %d-%d, scene %u, mean/max ms:", index - st_frames + 1, index,
               (unsigned)*(volatile uint32_t *)0x8C174E24);
        for (i = 0; i < ST_N; i++) ST_OUT(" %s %.2f/%.2f", st_name[i], st_sum[i] / st_frames, st_max[i]);
        ST_OUT("; worst work %.2f; %d late (%d of %d so far)\n", st_worst_work, st_late, st_total_late, st_total);
        memset(st_sum, 0, sizeof st_sum), memset(st_max, 0, sizeof st_max);
        st_frames = st_late = 0, st_worst_work = 0;
    }
    st_mark = now_ns();
}

static void pace(void)
{
    static uint64_t next;
    const char *e = getenv("IKA_FPS");
    double hz = e ? atof(e) : 27000000.0 / (858.0 * 525.0);      /* 59.94 */
    uint64_t now = now_ns(), step;
#ifdef IKA_MISTER
    if (mister_gl_vsynced()) return;    /* the core's swap waited for its vblank */
#endif
#ifndef IKA_SDL
    if (!e) return;                       /* headless (qemu): as fast as it goes unless asked */
#endif
    if (hz <= 0) return;
    step = (uint64_t)(1e9 / hz);
    if (!next || now > next + 4 * step) next = now;
    next += step;
    if (next > now) {
        struct timespec d;
        uint64_t w = next - now;
        d.tv_sec = (time_t)(w / 1000000000u), d.tv_nsec = (long)(w % 1000000000u);
        nanosleep(&d, NULL);
    }
}

#ifdef IKA_SDL
static void apply_rot(void)
{
    int sideways = rot & 1;
    SDL_RenderSetLogicalSize(ren, sideways ? RD_HEIGHT : RD_WIDTH, sideways ? RD_WIDTH : RD_HEIGHT);
    SDL_SetWindowSize(win, sideways ? RD_HEIGHT : RD_WIDTH, sideways ? RD_WIDTH : RD_HEIGHT);
}

static void show(void)
{
    SDL_Event ev;
    if (rot < 0) { const char *r = getenv("IKA_ROTATE"); rot = r ? atoi(r) & 3 : 0; }
    if (!win && !sdl_failed) {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0 ||
            !(win = SDL_CreateWindow("Ikaruga", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, RD_WIDTH, RD_HEIGHT,
                                     SDL_WINDOW_RESIZABLE)) ||
            !(ren = SDL_CreateRenderer(win, -1, 0)) ||
            !(tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, RD_WIDTH, RD_HEIGHT))) {
            fprintf(stderr, "ika: no window (%s): running headless\n", SDL_GetError());
            sdl_failed = 1;
        } else {
            apply_rot();
        }
    }
    if (!win) return;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT || (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE)) exit(0);
        if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_F10 && !ev.key.repeat) {
            rot = (rot + 1) & 3;
            apply_rot();
            fprintf(stderr, "ika: picture turned %d degrees\n", rot * 90);
        }
        ika_input_event(&ev);
    }
    SDL_UpdateTexture(tex, NULL, frame, RD_WIDTH * 4);
    SDL_RenderClear(ren);
    {
        int lw = rot & 1 ? RD_HEIGHT : RD_WIDTH, lh = rot & 1 ? RD_WIDTH : RD_HEIGHT;
        SDL_Rect dst = { (lw - RD_WIDTH) / 2, (lh - RD_HEIGHT) / 2, RD_WIDTH, RD_HEIGHT };
        SDL_RenderCopyEx(ren, tex, NULL, &dst, rot * 90.0, NULL, SDL_FLIP_NONE);
    }
    SDL_RenderPresent(ren);
}
#else
static void show(void) {}
#endif

/* the background plane (kmSetBackGroundPlane): its three vertices, kept for every frame; black before one is set */
static RD_VTX bg[3];
static int bg_set;

void ika_video_background(const float xyz[3][3], const uint32_t argb[3])
{
    int i;
    memset(bg, 0, sizeof bg);
    for (i = 0; i < 3; i++) {
        bg[i].x = xyz[i][0];
        bg[i].y = xyz[i][1];
        bg[i].z = 0;                /* rd's z is 1/w; the plane is behind everything (the PowerVR's is at 1e-5) */
        bg[i].base = argb[i];
    }
    bg_set = 1;
}

static void frame_start(void)
{
    rd_begin_frame();
    if (bg_set) rd_background_plane(bg);
    else rd_background(0xFF000000u);
}

/* rd's lists need a frame begun before the first triangle */
void ika_video_begin(void)
{
    static int began;
    if (!began) { began = 1; frame_start(); }
}

/* kmRender: the frame's lists drawn (into the frame buffer shown at the next vertical blank), the next frame begun */
void ika_video_render(void)
{
    const char *tp = getenv("IKA_TESTPAT");
    ika_video_begin();
    if (tp && atoi(tp) != 0) ika_ta_selftest();
    ika_stat_mark();
#ifdef IKA_MISTER
    mister_gl_draw();                   /* the lists drawn by the Pinedra core's GL (port/mister), shown at the vblank */
#else
    {   /* IKA_PCGL=1: the MiSTer's renderer on a GL of the PC's (host/gl_pc.c), for checking it; else rd_soft */
        extern int ika_pcgl_on(void), ika_pcgl_draw(void);
        if (!(ika_pcgl_on() && ika_pcgl_draw())) rd_end_frame(frame, RD_WIDTH);
    }
#endif
    ika_stat_part(ST_REND);
    ika_video_renders++;
    frame_start();
    ika_ta_frame();
}

/* F9 (jvs.c): a capture of the next frame: its picture (capture_N.bmp) and every strip it draws, with states, textures
   and vertices (capture_N.txt), in IKA_SHOTDIR, for a report of something drawn wrong */
extern int ika_capture_frame;
extern FILE *ika_capture_out;
void ika_capture_request(void)
{
    extern int ika_frame_count;
    char name[256];
    const char *dir = getenv("IKA_SHOTDIR");
    if (ika_capture_out) return;                    /* one at a time */
    ika_capture_frame = ika_frame_count + 1;
    snprintf(name, sizeof name, "%s%scapture_%d.txt", dir ? dir : "", dir ? "/" : "", ika_capture_frame);
    ika_capture_out = fopen(name, "w");
    if (ika_capture_out) fprintf(stderr, "ika: capturing frame %d to %s and capture_%d.bmp\n", ika_capture_frame, name,
                                 ika_capture_frame);
}

/* IKA_CAPAT=scene:n[,n...]: a capture (as F9's) of the frames n after the scene (8C174E24) first shows: the same
   moments of the attract's demo from two builds (the PC's and the MiSTer's), to compare what each drew */
static void capture_at(int index)
{
    static int base = -1, scene = -2, noff, off[8];
    int i;
    if (scene == -2) {
        const char *e = getenv("IKA_CAPAT");
        scene = -1;
        if (e) {
            scene = atoi(e);
            for (e = strchr(e, ':'); e && noff < 8; e = strchr(e, ',')) off[noff++] = atoi(++e);
        }
    }
    if (scene < 0) return;
    if (base < 0 && (int)*(volatile uint32_t *)0x8C174E24 == scene) base = index;
    if (base < 0) return;
    for (i = 0; i < noff; i++)
        if (index == base + off[i] - 1) ika_capture_request();
}

/* njWaitVBlank: what the last kmRender drew is shown, saved with IKA_SHOT, and the pace kept */
void ika_video_frame(int index)
{
    ika_video_begin();
    if (ika_capture_out && index == ika_capture_frame) {
        char name[256];
        const char *dir = getenv("IKA_SHOTDIR");
        snprintf(name, sizeof name, "%s%scapture_%d.bmp", dir ? dir : "", dir ? "/" : "", index);
#ifdef IKA_MISTER
        mister_gl_read(frame);              /* the GL's picture of it */
#endif
        save_bmp(name, frame, RD_WIDTH, RD_HEIGHT);
        fclose(ika_capture_out);
        ika_capture_out = 0;
        ika_capture_frame = -1;
        fprintf(stderr, "ika: captured %s\n", name);
    }
    capture_at(index);
#ifdef IKA_MISTER
    if (shot_wanted((unsigned)index)) mister_gl_read(frame);     /* the drawn frame, before it is shown */
#else
    {
        extern int ika_pcgl_on(void);
        extern void ika_pcgl_read(uint32_t *argb);
        if (ika_pcgl_on() && shot_wanted((unsigned)index)) ika_pcgl_read(frame);
    }
#endif
    if (shot_wanted((unsigned)index)) {
        char name[256];
        const char *dir = getenv("IKA_SHOTDIR");
        snprintf(name, sizeof name, "%s%sshot_%u.bmp", dir ? dir : "", dir ? "/" : "", (unsigned)index);
        save_bmp(name, frame, RD_WIDTH, RD_HEIGHT);
        fprintf(stderr, "ika: saved %s (%u strips in the last frame rendered, %u renders so far)\n", name,
                ika_ta_stat_last_render_strips, ika_video_renders);
    }
    {   /* IKA_NODRAW=2: nothing rasterised but the frames IKA_SHOT names (and the one before each): a picture from
           deep in a run at the cost of a run that draws nothing */
        static int some = -1;
        extern int rd_discard;
        if (some < 0) some = getenv("IKA_NODRAW") && atoi(getenv("IKA_NODRAW")) == 2;
        if (some) rd_discard = !(shot_wanted((unsigned)index + 1) || shot_wanted((unsigned)index + 2));
    }
    ika_stat_mark();
#ifdef IKA_MISTER
    if (mister_quit_pending() || ika_exit_code) exit(ika_exit_code);  /* Start and Coin held, the launcher's SIGTERM, or the
                                            Test switch (host/jvs.c: the test program is asked for): the run ends here */
    mister_gl_swap();
    mister_res_poll();                  /* a test's change of the picture's size (IKA_RES_AT, mister_pinedra.c) */
#else
    show();
#endif
    stat_part(ST_PRES);
    pace();
    stat_part(ST_WAIT);
}

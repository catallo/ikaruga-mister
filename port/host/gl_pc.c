/* gl_pc.c: the MiSTer's renderer (render/rd_gl1.c) on the PC, for checking it: IKA_PCGL=1 draws the frames with rd_gl1
   in place of rd_soft, into a framebuffer object of a GL context of its own with no window (EGL's surfaceless
   platform: Mesa's, its software rasterizer with LIBGL_ALWAYS_SOFTWARE=1), and IKA_SHOT's frames are read back from it.
   So a change to rd_gl1 can be compared picture by picture on the PC (pictures of two of its options, or two builds)
   before the cabinet. Pinedra's own extensions (the ordered translucency, the window vertices, the paletted textures)
   are not there: rd_gl1 leaves them out as it does where a driver lacks them, so it is rd_gl1's own paths that are
   drawn. EGL is opened at run time (libEGL.so.1): the PC build has no new library to link. IKA_GL1 gives the words
   (rd_gl1_options), as on the MiSTer. Run it with __EGL_VENDOR_LIBRARY_FILENAMES naming Mesa's vendor file, so no
   other GL driver is asked. */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../render/rd.h"
#include "../render/rd_gl1.h"

typedef void *EGLDisplay, *EGLConfig, *EGLContext, *EGLSurface;
typedef int32_t EGLint;
typedef unsigned EGLBoolean, EGLenum;
enum {
    EGL_NONE = 0x3038, EGL_ALPHA_SIZE = 0x3021, EGL_BLUE_SIZE = 0x3022, EGL_GREEN_SIZE = 0x3023, EGL_RED_SIZE = 0x3024,
    EGL_DEPTH_SIZE = 0x3025, EGL_SURFACE_TYPE = 0x3033, EGL_RENDERABLE_TYPE = 0x3040, EGL_PBUFFER_BIT = 0x0001,
    EGL_OPENGL_BIT = 0x0008, EGL_OPENGL_API = 0x30A2, EGL_WIDTH = 0x3057, EGL_HEIGHT = 0x3056,
    EGL_PLATFORM_SURFACELESS_MESA = 0x31DD
};

static void *lib;
static void *(*egl_proc)(const char *);
static int state;                       /* 0 not tried, 1 drawing, -1 could not */
static int pnd_shim;                    /* IKA_PCGL=2: Pinedra's two extensions stood in for (below) */

/* ---- Pinedra's two extensions, stood in for, so rd_gl1 takes the MiSTer's own paths (its strips, "direct", and the
   translucent list given in window space): GL_PND_window_vertices (a corner's x and y in the window's pixels, its z
   the window depth, its w the 1/w the PVR keeps) by each such corner made into clip space here (the window's place
   times 1/(1/w), and w = 1/(1/w): the same picture, the texture perspective-correct) and drawn with no matrices;
   GL_PND_ordered_translucency (the driver's ordering of the translucent list a pixel at a time, as the PVR) only
   named: those triangles are drawn in the order given. So what is checked here is exact for the opaque, punch-through
   and cut-out lists, and the translucent list's blending order is not the cabinet's. ---- */
typedef unsigned GLenum_;
enum { PND_ORDERED = 0x1D100, PND_WINDOW = 0x1D105, PND_LOWER_LEFT = 0x8CA1, GL_EXTENSIONS_ = 0x1F03,
       GL_FLOAT_ = 0x1406, GL_UNSIGNED_INT_ = 0x1405, GL_UNSIGNED_SHORT_ = 0x1403, GL_VIEWPORT_ = 0x0BA2,
       GL_PROJECTION_ = 0x1701, GL_MODELVIEW_ = 0x1700 };
static void (*r_enable)(GLenum_), (*r_disable)(GLenum_), (*r_vertex_pointer)(int, GLenum_, int, const void *);
static void (*r_draw_elements)(GLenum_, int, GLenum_, const void *), (*r_draw_arrays)(GLenum_, int, int);
static const unsigned char *(*r_get_string)(GLenum_);
static void (*r_matrix_mode)(GLenum_), (*r_push_matrix)(void), (*r_pop_matrix)(void), (*r_load_identity)(void);
static void (*r_get_integerv)(GLenum_, int *);
static int win_on, lower_left, matrix_mode = GL_MODELVIEW_;
static struct { int size; GLenum_ type; int stride; const void *ptr; } vp;
static float *clip;
static unsigned clip_room;

static void w_enable(GLenum_ c) { if (c == PND_WINDOW) win_on = 1; else if (c != PND_ORDERED) r_enable(c); }
static void w_disable(GLenum_ c) { if (c == PND_WINDOW) win_on = 0; else if (c != PND_ORDERED) r_disable(c); }
static void w_window_origin(GLenum_ o) { lower_left = o == PND_LOWER_LEFT; }
static void w_matrix_mode(GLenum_ m) { matrix_mode = m; r_matrix_mode(m); }
static void w_vertex_pointer(int size, GLenum_ type, int stride, const void *ptr)
{
    vp.size = size, vp.type = type, vp.stride = stride, vp.ptr = ptr;
    r_vertex_pointer(size, type, stride, ptr);
}
static const unsigned char *w_get_string(GLenum_ name)
{
    static char ext[16384];
    if (name != GL_EXTENSIONS_) return r_get_string(name);
    if (!ext[0]) snprintf(ext, sizeof ext, "%s GL_PND_ordered_translucency GL_PND_window_vertices", (const char *)r_get_string(name));
    return (const unsigned char *)ext;
}
/* corners lo..hi into clip space (clip[], the same index), and the arrays pointed at them; then drawn, then put back */
static int win_begin(unsigned lo, unsigned hi)
{
    int vpt[4];
    unsigned i, stride = vp.stride ? (unsigned)vp.stride : (unsigned)vp.size * 4;
    if (vp.type != GL_FLOAT_ || vp.size != 4) return 0;
    if (hi + 1 > clip_room) {
        float *p = realloc(clip, (size_t)(hi + 1) * 16);
        if (!p) return 0;
        clip = p, clip_room = hi + 1;
    }
    r_get_integerv(GL_VIEWPORT_, vpt);
    for (i = lo; i <= hi; i++) {
        const float *v = (const float *)((const char *)vp.ptr + (size_t)i * stride);
        float w = v[3] != 0.0f ? 1.0f / v[3] : 1.0f;
        float nx = 2.0f * (v[0] - (float)vpt[0]) / (float)vpt[2] - 1.0f;
        float ny = 2.0f * (v[1] - (float)vpt[1]) / (float)vpt[3] - 1.0f;
        float nz = 2.0f * v[2] - 1.0f;
        if (!lower_left) ny = -ny;
        clip[i * 4] = nx * w, clip[i * 4 + 1] = ny * w, clip[i * 4 + 2] = nz * w, clip[i * 4 + 3] = w;
    }
    r_vertex_pointer(4, GL_FLOAT_, 16, clip);
    r_matrix_mode(GL_PROJECTION_), r_push_matrix(), r_load_identity();
    r_matrix_mode(GL_MODELVIEW_), r_push_matrix(), r_load_identity();
    return 1;
}
static void win_end(void)
{
    r_matrix_mode(GL_PROJECTION_), r_pop_matrix();
    r_matrix_mode(GL_MODELVIEW_), r_pop_matrix();
    r_matrix_mode(matrix_mode);
    r_vertex_pointer(vp.size, vp.type, vp.stride, vp.ptr);
}
static void w_draw_elements(GLenum_ mode, int count, GLenum_ type, const void *ix)
{
    unsigned lo = ~0u, hi = 0, i;
    if (win_on && count > 0 && (type == GL_UNSIGNED_INT_ || type == GL_UNSIGNED_SHORT_)) {
        for (i = 0; i < (unsigned)count; i++) {
            unsigned k = type == GL_UNSIGNED_INT_ ? ((const uint32_t *)ix)[i] : ((const uint16_t *)ix)[i];
            lo = k < lo ? k : lo, hi = k > hi ? k : hi;
        }
        if (win_begin(lo, hi)) { r_draw_elements(mode, count, type, ix); win_end(); return; }
    }
    r_draw_elements(mode, count, type, ix);
}
static void w_draw_arrays(GLenum_ mode, int first, int count)
{
    if (win_on && count > 0 && win_begin((unsigned)first, (unsigned)(first + count - 1))) {
        r_draw_arrays(mode, first, count);
        win_end();
        return;
    }
    r_draw_arrays(mode, first, count);
}

static void *proc(const char *name)
{
    static const struct { const char *name; void *wrap; void **real; } wraps[] = {
        { "glEnable", (void *)w_enable, (void **)&r_enable }, { "glDisable", (void *)w_disable, (void **)&r_disable },
        { "glVertexPointer", (void *)w_vertex_pointer, (void **)&r_vertex_pointer },
        { "glDrawElements", (void *)w_draw_elements, (void **)&r_draw_elements },
        { "glDrawArrays", (void *)w_draw_arrays, (void **)&r_draw_arrays },
        { "glGetString", (void *)w_get_string, (void **)&r_get_string },
        { "glMatrixMode", (void *)w_matrix_mode, (void **)&r_matrix_mode },
        { "glWindowOriginPND", (void *)w_window_origin, NULL } };
    unsigned i;
    if (pnd_shim) {
        for (i = 0; i < sizeof wraps / sizeof wraps[0]; i++)
            if (!strcmp(name, wraps[i].name)) {
                if (wraps[i].real) *wraps[i].real = egl_proc(name);
                return wraps[i].wrap;
            }
    }
    return egl_proc(name);
}

int ika_pcgl_on(void)
{
    static int on = -1;
    if (on < 0) on = getenv("IKA_PCGL") != NULL && atoi(getenv("IKA_PCGL")) != 0;
    return on;
}

static int open_gl(void)
{
    EGLDisplay (*get_platform_display)(EGLenum, void *, const EGLint *);
    EGLBoolean (*initialize)(EGLDisplay, EGLint *, EGLint *);
    EGLBoolean (*bind_api)(EGLenum);
    EGLBoolean (*choose_config)(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *);
    EGLContext (*create_context)(EGLDisplay, EGLConfig, EGLContext, const EGLint *);
    EGLSurface (*create_pbuffer)(EGLDisplay, EGLConfig, const EGLint *);
    EGLBoolean (*make_current)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    static const EGLint config_want[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
                                          EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
                                          EGL_DEPTH_SIZE, 24, EGL_NONE };
    static const EGLint pbuffer_size[] = { EGL_WIDTH, RD_WIDTH, EGL_HEIGHT, RD_HEIGHT, EGL_NONE };
    EGLDisplay dpy;
    EGLConfig cfg;
    EGLContext ctx;
    EGLSurface surf;
    EGLint n = 0, major, minor;
    const char *words = getenv("IKA_GL1");

    lib = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!lib) { fprintf(stderr, "pcgl: %s\n", dlerror()); return 0; }
    *(void **)&egl_proc = dlsym(lib, "eglGetProcAddress");
    if (!egl_proc) { fprintf(stderr, "pcgl: no eglGetProcAddress\n"); return 0; }
    *(void **)&get_platform_display = egl_proc("eglGetPlatformDisplayEXT");
    *(void **)&initialize = dlsym(lib, "eglInitialize");
    *(void **)&bind_api = dlsym(lib, "eglBindAPI");
    *(void **)&choose_config = dlsym(lib, "eglChooseConfig");
    *(void **)&create_context = dlsym(lib, "eglCreateContext");
    *(void **)&create_pbuffer = dlsym(lib, "eglCreatePbufferSurface");
    *(void **)&make_current = dlsym(lib, "eglMakeCurrent");
    if (!get_platform_display || !initialize || !bind_api || !choose_config || !create_context || !create_pbuffer ||
        !make_current) { fprintf(stderr, "pcgl: EGL entry points missing\n"); return 0; }
    dpy = get_platform_display(EGL_PLATFORM_SURFACELESS_MESA, NULL, NULL);
    if (!dpy || !initialize(dpy, &major, &minor)) { fprintf(stderr, "pcgl: no surfaceless EGL display\n"); return 0; }
    if (!bind_api(EGL_OPENGL_API) || !choose_config(dpy, config_want, &cfg, 1, &n) || n < 1) {
        fprintf(stderr, "pcgl: no OpenGL config\n");
        return 0;
    }
    ctx = create_context(dpy, cfg, NULL, NULL);         /* (no attributes: the compatibility profile, the fixed function) */
    surf = ctx ? create_pbuffer(dpy, cfg, pbuffer_size) : NULL;
    if (!ctx || !surf || !make_current(dpy, surf, surf, ctx)) { fprintf(stderr, "pcgl: no context\n"); return 0; }
    pnd_shim = atoi(getenv("IKA_PCGL")) == 2;
    if (pnd_shim) {
        *(void **)&r_push_matrix = egl_proc("glPushMatrix");
        *(void **)&r_pop_matrix = egl_proc("glPopMatrix");
        *(void **)&r_load_identity = egl_proc("glLoadIdentity");
        *(void **)&r_get_integerv = egl_proc("glGetIntegerv");
        *(void **)&r_matrix_mode = egl_proc("glMatrixMode");
        *(void **)&r_vertex_pointer = egl_proc("glVertexPointer");
    }
    rd_gl1_options(words != NULL ? words : "less pool clut merge order feed glowt strips cutout tiny=0.5");
    if (!rd_gl1_init(proc)) { fprintf(stderr, "pcgl: rd_gl1_init failed\n"); return 0; }
    {   /* IKA_TURN=2 (a test's): the picture half way round, as the MiSTer's OSD "Rotate: Flip" (a frame of its own shape;
           the quarter turns need a frame on end, which this one is not) */
        const char *t = getenv("IKA_TURN");
        rd_gl1_turn(t != NULL && atoi(t) == 2 ? 2 : 0);
    }
    rd_gl1_size(RD_WIDTH, RD_HEIGHT);
    if (!rd_gl1_offscreen(RD_WIDTH, RD_HEIGHT)) { fprintf(stderr, "pcgl: no framebuffer objects\n"); return 0; }
    fprintf(stderr, "pcgl: rd_gl1 on EGL %d.%d (surfaceless), words \"%s\"%s\n", major, minor,
            words != NULL ? words : "(the MiSTer's)", pnd_shim ? ", Pinedra's extensions stood in for" : "");
    return 1;
}

/* kmRender's: the frame's lists drawn by rd_gl1; 0 when it could not (rd_soft then draws) */
int ika_pcgl_draw(void)
{
    if (state == 0) state = open_gl() ? 1 : -1;
    if (state < 0) return 0;
    rd_gl1_offscreen(RD_WIDTH, RD_HEIGHT);      /* bound again each frame: rd_gl1_read leaves framebuffer 0 bound */
    rd_gl1_end_frame();
    {   /* IKA_PCGL_STATS=N: every Nth frame's draws, triangles and uploads */
        static int every = -1, count;
        if (every < 0) every = getenv("IKA_PCGL_STATS") ? atoi(getenv("IKA_PCGL_STATS")) : 0;
        if (every > 0 && ++count % every == 0)
            fprintf(stderr, "pcgl: frame %d: %d batches (%d solid), %d triangles, %d uploads (%u KB), %d textures\n", count,
                    rd_gl1_stats.batches, rd_gl1_stats.solid, rd_gl1_stats.tris, rd_gl1_stats.uploads,
                    rd_gl1_stats.upload_bytes / 1024, rd_gl1_stats.textures);
    }
    return 1;
}

/* what it drew, into argb (RD_WIDTH by RD_HEIGHT, rows from the top) */
void ika_pcgl_read(uint32_t *argb)
{
    if (state > 0) rd_gl1_read(argb);
}

/*
 * mister_input.c  The controls as jvs.c's switch bytes: from the MiSTer launcher's pads (IKA_JOY_SHM, the wrapper's
 * shared page: a mask per player in the core's order), else from Linux's input devices (/dev/input/event*), looked for
 * again every two seconds: a keyboard as the PC's keys, and pads by place (the first pad player 1's, the second
 * player 2's). Adapted from CvS2's ports/port/mister/mister_input.c; the bits are Ikaruga's JVS ones.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "mister_front.h"

/* the switches as (byte index << 8) | mask, the byte pairs jvs.c answers with (SW_ in jvs.c) */
#define J_UP 0x0020
#define J_DOWN 0x0010
#define J_LEFT 0x0008
#define J_RIGHT 0x0004
#define J_B1 0x0002
#define J_B2 0x0001
#define J_START 0x0080
#define J_SERVICE 0x0040
#define J_B3 0x0180
#define J_B4 0x0140
#define J_B5 0x0120
#define J_B6 0x0110
#define SYS_TEST 0x80

#define MAX_DEVS 8

typedef struct {
    int fd;
    char path[64];
    int pad;                        /* 0 a keyboard */
    int player;                     /* a pad's player (0, 1) */
    uint8_t held[2][2];             /* the switch bytes held, per player */
    uint8_t coin[2];                /* the coin switches held (a keyboard's two; a pad's Select on its player) */
    int test;
    int select, start;
    uint64_t quit_since;            /* Start and Select held since (mister_us) */
    int abs_lo[ABS_HAT0Y + 1], abs_hi[ABS_HAT0Y + 1];
    uint8_t axes[2][2];             /* the stick and hat, per player's switch bytes */
} DEV;

static DEV devs[MAX_DEVS];
static int ndevs;
static uint64_t next_scan;
static int quit_req;

static int bit(const unsigned long* bits, int n) {
    return (bits[n / (8 * sizeof(long))] >> (n % (8 * sizeof(long)))) & 1;
}

static void add(const char* path) {
    unsigned long keys[KEY_MAX / (8 * sizeof(long)) + 1], abs[ABS_MAX / (8 * sizeof(long)) + 1];
    char name[128] = "";
    DEV* d;
    int fd, i, pads = 0;
    for (i = 0; i < ndevs; i++) {
        if (strcmp(devs[i].path, path) == 0) {
            return;
        }
    }
    if (ndevs == MAX_DEVS || (fd = open(path, O_RDONLY | O_NONBLOCK)) < 0) {
        return;
    }
    memset(keys, 0, sizeof keys);
    memset(abs, 0, sizeof abs);
    ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
    ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs);
    ioctl(fd, EVIOCGNAME(sizeof name), name);
    d = &devs[ndevs];
    memset(d, 0, sizeof *d);
    d->fd = fd;
    snprintf(d->path, sizeof d->path, "%s", path);
    if (bit(keys, BTN_SOUTH) || bit(keys, BTN_JOYSTICK) || bit(keys, BTN_TRIGGER_HAPPY1)) {
        d->pad = 1;
    } else if (!bit(keys, KEY_A) || !bit(keys, KEY_ENTER)) {
        close(fd);                  /* neither a pad nor a keyboard (a mouse, the power button) */
        return;
    }
    for (i = 0; i <= ABS_HAT0Y; i++) {
        struct input_absinfo a;
        if (bit(abs, i) && ioctl(fd, EVIOCGABS(i), &a) == 0) {
            int third = (a.maximum - a.minimum) / 3;
            d->abs_lo[i] = a.minimum + third, d->abs_hi[i] = a.maximum - third;
        }
    }
    for (i = 0; i < ndevs; i++) {
        pads += devs[i].pad;
    }
    d->player = d->pad ? pads % 2 : 0;
    ndevs++;
    fprintf(stderr, "input: %s (%s), %s\n", path, name,
            d->pad ? (d->player ? "player 2's pad" : "player 1's pad") : "keyboard");
}

static void scan(void) {
    DIR* dir = opendir("/dev/input");
    struct dirent* e;
    char path[64];
    if (dir == NULL) {
        return;
    }
    while ((e = readdir(dir)) != NULL) {
        if (strncmp(e->d_name, "event", 5) == 0) {
            snprintf(path, sizeof path, "/dev/input/%.40s", e->d_name);
            add(path);
        }
    }
    closedir(dir);
}

static void drop(int i) {
    fprintf(stderr, "input: %s gone\n", devs[i].path);
    close(devs[i].fd);
    devs[i] = devs[--ndevs];
}

/* a keyboard key's switch (J_), and the player side it is for */
static uint32_t key_bit(int code, int* side) {
    static const struct {
        int code, side;
        uint32_t bit;
    } keys[] = {
        { KEY_UP, 0, J_UP }, { KEY_DOWN, 0, J_DOWN }, { KEY_LEFT, 0, J_LEFT }, { KEY_RIGHT, 0, J_RIGHT },
        { KEY_Z, 0, J_B1 }, { KEY_X, 0, J_B2 }, { KEY_C, 0, J_B3 }, { KEY_1, 0, J_START }, { KEY_9, 0, J_SERVICE },
        { KEY_I, 1, J_UP }, { KEY_K, 1, J_DOWN }, { KEY_J, 1, J_LEFT }, { KEY_L, 1, J_RIGHT },
        { KEY_R, 1, J_B1 }, { KEY_T, 1, J_B2 }, { KEY_Y, 1, J_B3 }, { KEY_2, 1, J_START },
    };
    size_t i;
    for (i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (keys[i].code == code) {
            *side = keys[i].side;
            return keys[i].bit;
        }
    }
    return 0;
}

/* a pad's button by place (CvS2's mapping: West and North light and medium punch, the shoulders heavy, South and
   East the kicks, the triggers the heavy kick), or 0 */
static uint32_t pad_bit(int code) {
    switch (code) {
    case BTN_WEST: return J_B1;
    case BTN_NORTH: return J_B2;
    case BTN_TL: case BTN_TR: return J_B3;
    case BTN_SOUTH: return J_B4;
    case BTN_EAST: return J_B5;
    case BTN_TL2: case BTN_TR2: return J_B6;
    case BTN_START: return J_START;
    case BTN_DPAD_UP: return J_UP;
    case BTN_DPAD_DOWN: return J_DOWN;
    case BTN_DPAD_LEFT: return J_LEFT;
    case BTN_DPAD_RIGHT: return J_RIGHT;
    case BTN_TRIGGER: return J_B1;
    case BTN_THUMB: return J_B2;
    case BTN_THUMB2: return J_B3;
    case BTN_TOP: return J_B4;
    case BTN_TOP2: return J_B5;
    case BTN_PINKIE: return J_B6;
    case BTN_BASE4: return J_START;
    default: return 0;
    }
}

static void set_bit(uint8_t held[2][2], int side, uint32_t b, int on) {
    uint8_t* byte = &held[side][b >> 8];
    if (on) {
        *byte |= (uint8_t)b;
    } else {
        *byte &= (uint8_t)~b;
    }
}

static void axis(DEV* d, int code, int value) {
    uint32_t lo, hi;
    int s = d->player;
    if (code == ABS_X || code == ABS_HAT0X) {
        lo = J_LEFT, hi = J_RIGHT;
    } else if (code == ABS_Y || code == ABS_HAT0Y) {
        lo = J_UP, hi = J_DOWN;
    } else {
        return;
    }
    set_bit(d->axes, s, lo, 0), set_bit(d->axes, s, hi, 0);
    if (value <= d->abs_lo[code]) {
        set_bit(d->axes, s, lo, 1);
    } else if (value >= d->abs_hi[code]) {
        set_bit(d->axes, s, hi, 1);
    }
}

static void read_dev(int i) {
    DEV* d = &devs[i];
    struct input_event ev[32];
    for (;;) {
        ssize_t n = read(d->fd, ev, sizeof ev);
        int k;
        if (n <= 0) {
            if (n < 0 && errno == ENODEV) {
                drop(i);
            }
            return;
        }
        for (k = 0; k < (int)(n / sizeof ev[0]); k++) {
            const struct input_event* e = &ev[k];
            int side = 0;
            uint32_t b;
            if (e->type == EV_ABS && d->pad) {
                axis(d, e->code, e->value);
                continue;
            }
            if (e->type != EV_KEY || e->value == 2) {
                continue;
            }
            if (d->pad) {
                if (e->code == BTN_SELECT) {
                    d->select = e->value != 0;
                    d->coin[d->player] = e->value != 0;
                }
                if (e->code == BTN_START) {
                    d->start = e->value != 0;
                }
                b = pad_bit(e->code);
                if (b != 0) {
                    set_bit(d->held, d->player, b, e->value != 0);
                }
            } else {
                if (e->code == KEY_5) {
                    d->coin[0] = e->value != 0;
                } else if (e->code == KEY_6) {
                    d->coin[1] = e->value != 0;
                } else if (e->code == KEY_F2) {
                    d->test = e->value != 0;
                } else if (e->code == KEY_ESC && e->value == 1) {
                    quit_req = 1;
                } else {
                    b = key_bit(e->code, &side);
                    if (b != 0) {
                        set_bit(d->held, side, b, e->value != 0);
                    }
                }
            }
        }
    }
}

/* the wrapper's page (IKA_JOY_SHM): the magic, version, each player's mask in the core's order (CvS2's layout) */
#define JOY_MAGIC 0x52414B49u        /* "IKAR": the page's magic, as the wrapper writes it */
typedef struct {
    uint32_t magic, version;
    uint32_t joy_mask[2];
    int8_t left_x[2], left_y[2], right_x[2], right_y[2];
    uint32_t unpack_kb, unpack_kb_total;
    char unpack_name[32];
    uint32_t osd_opens, osd_visible;     /* version 2: the OSD's opens (host/backup.c writes the saves then) */
    /* version 3: the OSD's own options for the game (the wrapper keeps them, in games/ikaruga/options.txt): the count
       is 0 until they are set. Read once, as the game starts */
    uint32_t opt_seq, opt_width, opt_lines, opt_soft, opt_chain, opt_rotate;
} JOY_SHM;

static volatile JOY_SHM* joy;
static int joy_tried;

static int joy_open(void) {
    const char* path = getenv("IKA_JOY_SHM");
    int fd;
    if (joy_tried) {
        return joy != NULL;
    }
    joy_tried = 1;
    if (path == NULL || (fd = open(path, O_RDWR)) < 0) {
        return 0;
    }
    joy = mmap(NULL, sizeof *joy, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (joy == MAP_FAILED || joy->magic != JOY_MAGIC || joy->version < 1 || joy->version > 3) {
        fprintf(stderr, "input: %s is not the wrapper's pads\n", path);
        joy = NULL;
        return 0;
    }
    fprintf(stderr, "input: the wrapper's pads, from %s (page version %u%s)\n", path, (unsigned)joy->version,
            joy->version >= 3 ? ": the OSD's opens and options" : joy->version == 2 ? ": the OSD's opens" :
            ": no OSD opens, an older MiSTer_IKARUGA");
    return 1;
}

/* the OSD's options (mister_pinedra.c reads them as the game starts): the picture's width and lines, the 3D textures
   soft, the chain's box large, the picture's turn in quarters (the OSD's Rotate 1, its Flip 2: 0 none, 1 a quarter to the
   left, 2 half way round, 3 a quarter to the right). Returns their count (0: none, an older wrapper or no wrapper) */
unsigned mister_options(int* width, int* lines, int* soft, int* chain, int* rotate) {
    unsigned seq;
    if (!joy_open() || joy->version < 3 || (seq = joy->opt_seq) == 0) {
        return 0;
    }
    *width = (int)joy->opt_width, *lines = (int)joy->opt_lines, *soft = joy->opt_soft != 0, *chain = joy->opt_chain != 0;
    *rotate = joy->opt_rotate <= 3 ? (int)joy->opt_rotate : 0;
    return seq;
}

/* the first start's unpacking of the GD-ROM (host/unpack.c) shown on the OSD: the wrapper draws a bar from the page's
   counts, in KB, while the total is not 0 (host/main.c calls this as the unpacking goes) */
void ika_unpack_progress(uint32_t done_kb, uint32_t total_kb) {
    static const char name[] = "Ikaruga (gdl-0010.chd)";
    size_t i;
    if (!joy_open()) {
        return;
    }
    for (i = 0; i + 1 < sizeof joy->unpack_name && name[i] != 0; i++) {
        joy->unpack_name[i] = name[i];
    }
    joy->unpack_name[i] = 0;
    joy->unpack_kb = done_kb;
    __sync_synchronize();
    joy->unpack_kb_total = total_kb;
}

/* the OSD's opens so far (0 with an older wrapper): host/backup.c writes the saves when it moves */
unsigned ika_osd_opens(void) {
    return joy_open() && joy->version >= 2 ? joy->osd_opens : 0;
}

/* a quit's buttons held for two seconds by the clock, whatever the frame rate */
#define QUIT_US 2000000u

static int quit_held(uint64_t* since, int down, uint64_t now) {
    if (!down) {
        *since = 0;
        return 0;
    }
    if (*since == 0) {
        *since = now;
    }
    return now - *since >= QUIT_US;
}

/* the page's bit order: right, left, down, up, B1..B6 (LP..HK), Start, Coin, Test, Service; 11 coin, 12 test */
static void joy_read(unsigned out[2][2], unsigned* sys, unsigned coin_down[2], uint64_t now) {
    static const uint32_t bits[] = { J_RIGHT, J_LEFT, J_DOWN, J_UP, J_B1, J_B2, J_B3, J_B4, J_B5, J_B6, J_START, 0, 0,
                                     J_SERVICE };
    static uint64_t held[2];
    int p, i;
    for (p = 0; p < 2; p++) {
        uint32_t m = joy->joy_mask[p];
        if (quit_held(&held[p], (m & 0xC00) == 0xC00, now)) {
            quit_req = 1;
        }
        for (i = 0; i < (int)(sizeof bits / sizeof bits[0]); i++) {
            if ((m >> i & 1) && bits[i] != 0) {
                out[p][bits[i] >> 8] |= bits[i] & 0xFF;
            }
        }
        coin_down[p] |= m >> 11 & 1;
        if (p == 0 && (m >> 14 & 1)) {      /* the OSD's "Game menu": the game's own menu (host/lib.c) */
            extern int ika_menu_request;
            ika_menu_request = 1;
        }
        if (p == 0 && (m >> 12 & 1)) {
            *sys |= SYS_TEST;
        }
    }
}

static void read_all(unsigned out[2][2], unsigned* sys, unsigned coin_down[2]);
/* (the Test switch is host/jvs.c's to take: it opens the game's own menu) */
void mister_read_devices(unsigned out[2][2], unsigned* sys, unsigned coin_down[2]) {
    read_all(out, sys, coin_down);
    /* (the picture's size and the textures' look were changed here by Start and a button held with a direction, until
       2026-12-01: they are the OSD's options now, mister_options) */
}

static void read_all(unsigned out[2][2], unsigned* sys, unsigned coin_down[2]) {
    uint64_t now = mister_us();
    int i, p, k;
    if (joy_open()) {
        joy_read(out, sys, coin_down, now);
        return;
    }
    if (now >= next_scan) {
        scan();
        next_scan = now + 2000000;
    }
    for (i = ndevs - 1; i >= 0; i--) {
        read_dev(i);
    }
    for (i = 0; i < ndevs; i++) {
        DEV* d = &devs[i];
        for (p = 0; p < 2; p++) {
            for (k = 0; k < 2; k++) {
                out[p][k] |= d->held[p][k] | d->axes[p][k];
            }
        }
        for (p = 0; p < 2; p++) {
            coin_down[p] |= d->coin[p];
        }
        if (d->test) {
            *sys |= SYS_TEST;
        }
        if (d->pad && quit_held(&d->quit_since, d->start && d->select, now)) {
            quit_req = 1;
        }
    }
}

int mister_quit_requested(void) {
    return quit_req;
}

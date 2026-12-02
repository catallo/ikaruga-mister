/*
 * mister_audio.c  The sound to /dev/MrAudio, the MiSTer's ring in DDR3 that the core's ALSA mixer plays at 48 kHz.
 * Adapted from CvS2's ports/port/mister/mister_audio.c: each frame's 44.1 kHz samples resampled, stretched by up to
 * 0.5% to keep about three frames queued by the FPGA's own count (a read of the device says how many bytes it has).
 * Not taken from CvS2: its thread for making the sound and its guard thread for a dry ring; a dry ring here is
 * brought back up from silence on the next frame (a fade in), and the frame is made on the game's thread.
 */

#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mister_front.h"

#define SND_RATE 44100
#define OUT_RATE 48000
#define TARGET 3.0                          /* frames kept queued */
#define FRAME_BYTES (OUT_RATE / 59.94 * 4)
#define FADE 128                            /* samples to fade in after a dry ring */

static int dev = -1;
static int64_t pos;                         /* in 2^-32 of an input sample */
static int16_t in_last[2];
static double level = -1;
static int dry, dropped, played;
static unsigned dry_left = 40;              /* the dry logs, at most this many */

/* IKA_MRAUDIO=path: the device's path (a test's named pipe, port/tools/fake_mraudio.py); IKA_MRAUDIO_STATUS=path: the
   file its status is read from (default: the same path). IKA_MRAUDIO=0: the sound made, not played */
static const char* dev_path(void) {
    const char* p = getenv("IKA_MRAUDIO");
    return p != NULL && !(p[0] == '0' && p[1] == 0) && p[0] != 0 ? p : "/dev/MrAudio";
}

static int queued(void) {
    char text[128];
    unsigned rptr, wptr, len;
    ssize_t n;
    const char* st = getenv("IKA_MRAUDIO_STATUS");
    int fd = open(st != NULL ? st : dev_path(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    n = read(fd, text, sizeof text - 1);
    close(fd);
    if (n <= 0) {
        return -1;
    }
    text[n] = 0;
    if (sscanf(text, "rptr: %u, wptr: %u, len: %u", &rptr, &wptr, &len) != 3) {
        return -1;
    }
    return (int)len;
}

static void put(const int16_t* s, int n) {
    const char* p = (const char*)s;
    size_t left = (size_t)n * 4;
    while (left > 0) {
        ssize_t w = write(dev, p, left);
        if (w <= 0) {
            return;
        }
        p += w, left -= (size_t)w;
    }
}

/* the frame's samples at the output's rate, stretched; fade_in brings the first ones up from silence */
static void queue(const int16_t* in, int n, double stretch, int fade_in) {
    static int16_t out[2 * 2048];
    int64_t step = (int64_t)(4294967296.0 * SND_RATE / (OUT_RATE * (1.0 + stretch)));
    int o = 0, k;
    while (o < 2048) {
        int i = (int)(pos >> 32), c;
        int32_t f = (int32_t)((uint32_t)pos >> 17);
        if (i >= n) {
            break;
        }
        for (c = 0; c < 2; c++) {
            int32_t a = i == 0 ? in_last[c] : in[(i - 1) * 2 + c], b = in[i * 2 + c];
            out[o * 2 + c] = (int16_t)(a + (((b - a) * f + 16384) >> 15));
        }
        o++;
        pos += step;
    }
    pos -= (int64_t)n << 32;
    in_last[0] = in[(n - 1) * 2];
    in_last[1] = in[(n - 1) * 2 + 1];
    for (k = 0; fade_in && k < FADE && k < o; k++) {
        out[k * 2] = (int16_t)(out[k * 2] * k / FADE);
        out[k * 2 + 1] = (int16_t)(out[k * 2 + 1] * k / FADE);
    }
    put(out, o);
}

int mister_audio_open(void) {
    static const int16_t quiet[2 * 512];
    const char* off = getenv("IKA_MRAUDIO");
    if (off != NULL && off[0] == '0' && off[1] == 0) {
        return 0;                           /* the sound made but not played */
    }
    dev = open(dev_path(), O_WRONLY | O_CLOEXEC);
    if (dev < 0) {
        fprintf(stderr, "audio: %s can't be opened\n", dev_path());
        return 0;
    }
    put(quiet, 512);                        /* a period of silence first */
    fprintf(stderr, "audio: to %s\n", dev_path());
    return 1;
}

int mister_audio_on(void) {
    return dev >= 0;
}

extern volatile const char *mister_phase;
void mister_audio_put(const int16_t* s, int n) {
    mister_phase = "writing sound (/dev/MrAudio)";
    double frames, stretch;
    int q, fade = 0;
    if (dev < 0 || n <= 0) {
        return;
    }
    if ((q = queued()) < 0) {
        return;
    }
    frames = q / FRAME_BYTES;
    if (frames < 0.25) {
        /* ran dry: silence ahead to fill the ring again, then this frame brought up from it */
        int fill = (int)((TARGET - 1) * OUT_RATE / 59.94);
        if (dry_left > 0) {
            dry_left--;
            fprintf(stderr, "audio: ran dry (%d frames played so far)\n", played);
        }
        put((const int16_t[2 * 2048]){ 0 }, fill < 2048 ? fill : 2048);
        level = TARGET - 1;
        fade = 1;
        dry++;
    } else if (frames > 4 * TARGET) {
        level = TARGET;
        dropped++;
        return;
    }
    level = level < 0 ? frames : level + (frames - level) * 0.05;
    stretch = (TARGET - level) * 0.0025;
    stretch = stretch > 0.005 ? 0.005 : stretch < -0.005 ? -0.005 : stretch;
    /* in pieces that fit queue()'s output (2048 samples at 48 kHz: 1800 in at 44.1 kHz makes at most 1965 out, the
       stretch included). The real-time pacing hands over more than a frame's samples when a frame was late (up to 100
       ms): queue() dropped what did not fit, its position ran ahead of its input, and the next call read before it */
    while (n > 0) {
        int m = n > 1800 ? 1800 : n;
        queue(s, m, stretch, fade);
        s += m * 2;
        n -= m;
        fade = 0;
    }
    played++;
}

void mister_audio_close(void) {
    if (dev >= 0) {
        fprintf(stderr, "audio: %d frames played, %d ran dry, %d dropped\n", played, dry, dropped);
        close(dev);
        dev = -1;
    }
}

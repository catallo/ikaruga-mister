/* own_heap_check.c: the port's own heap (port/own/own_sys.c) against the decompiled system library's
   (match/src/sy_malloc.c): this file is linked once with each and makes the same 2,000,000 random calls of syMalloc and
   syFree in a heap of 1 MB at the game's own place, small enough to run out; every block's address and, now and
   then, the whole heap's bytes (the headers and the free ring are in it) are folded into a sum printed as it goes,
   and the two outputs must be the same file. port/tools/own_check.sh builds and runs both. The arcade's variables
   are in its image (work/main.bin, the argument), put where the game has it. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

typedef uint32_t u32;
void syMallocInit(void *heap, u32 size);
void *syMalloc(u32 nbytes);
void syFree(void *p);

/* the decompiled allocator's routines, for its table in the image; the mask it raises around them */
extern void *sygMallocIF[4];
void *syMalloc_default_malloc(u32 n) __attribute__((weak));
void syMalloc_default_free(void *p) __attribute__((weak));
void *syMalloc_default_realloc(void *p, u32 n) __attribute__((weak));
void *syMalloc_default_calloc(u32 n, u32 size) __attribute__((weak));
static int mask, masked;
int get_imask(void) { return mask; }
int set_imask(int level) { int old = mask; mask = level; masked += level == 15; return old; }

/* what the port's own file wants besides */
uint8_t *DAT_8c0d5774;

static u32 seed = 0x13579BDu, sum = 2166136261u;
static u32 rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static void mix(const void *p, size_t n) { const uint8_t *b = p; while (n--) sum = (sum ^ *b++) * 16777619u; }

#define HEAP 0x8C400000u
#define HEAP_BYTES (1u << 20)
#define HELD 600

int main(int argc, char **argv)
{
    static void *held[HELD];
    static u32 size[HELD];
    FILE *img;
    uint8_t *ram = mmap((void *)0x8C000000u, 0x1000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    int i, none = 0;

    if (argc < 2 || ram == MAP_FAILED || (img = fopen(argv[1], "rb")) == NULL || fread(ram + 0x20000, 1, 0x100000, img) == 0) {
        fprintf(stderr, "own_heap_check main.bin\n");
        return 1;
    }
    memset(ram + 0x100000, 0, 0x100000);       /* the game's variables start clear */
    if (syMalloc_default_malloc) {
        sygMallocIF[0] = syMalloc_default_malloc, sygMallocIF[1] = syMalloc_default_free;
        sygMallocIF[2] = syMalloc_default_realloc, sygMallocIF[3] = syMalloc_default_calloc;
    }
    syMallocInit((void *)(uintptr_t)(HEAP + 4), HEAP_BYTES - 40);       /* (not on a unit's edge) */
    for (i = 0; i < 2000000; i++) {
        int k = (int)(rnd() % HELD);
        if (held[k]) {
            syFree(held[k]);
            held[k] = 0;
        } else {
            /* small blocks mostly, some of a few KB, a big one now and then; 0 bytes too */
            u32 pick = rnd() % 100, n = pick < 70 ? rnd() % 200 : pick < 97 ? rnd() % 6000 : rnd() % 200000;
            void *p = syMalloc(n);
            u32 at = (u32)(uintptr_t)p;
            mix(&at, 4);
            none += p == 0;
            if (p) {
                memset(p, (int)(rnd() & 0xFF), n);
                held[k] = p, size[k] = n;
            }
        }
        if (rnd() % 5000 == 0) syFree(0);
        if (i % 4096 == 4095) mix(ram + (HEAP - 0x8C000000u), HEAP_BYTES), mix(ram + 0x11B170, 32);
        if (i % 250000 == 249999) printf("%d calls: %08x (%d times no room, the mask raised %d times)\n", i + 1, sum, none, masked);
    }
    return 0;
}

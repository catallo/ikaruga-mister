/* g2.c: Shinobi's G2-bus copies (8C02B094 and 8C02B450 in the program; no Sega name found yet), which Sega's sound
   library uses for every access to the AICA: its registers and its RAM, the sound driver's state included. On the
   NAOMI they copy `count` units of `size` bytes over the G2 bus with every interrupt masked, waiting on the bus's FIFO;
   here the AICA is emulated, so:
     - an AICA register address (0xA0700000-0xA07FFFFF, and its 0x00700000 view) goes to the chip (ika_aica_rd/wr);
     - AICA RAM (0xA0800000 on, the mapped memory) is plain memory, and before each read of it the chip's ARM7 runs a
       little (ika_aica_pump), so the library's loops that wait for the driver to answer can end;
     - other addresses are plain memory.
   The modes: an address moves on by `size` after each unit unless its mode is 0 (a fixed address, as a register). The
   calls seen so far copy one unit; checked against more callers as the library's C lands. Returns 0 (done). */
#include <stdint.h>
#include <string.h>
#include "port_aica_host.h"

void ika_aica_code_dirty(void);

static int is_reg(uint32_t a) { a &= 0x1FFFFFFFu; return a >= 0x00700000u && a < 0x00800000u; }
static int is_ram(uint32_t a) { a &= 0x1FFFFFFFu; return a >= 0x00800000u && a < 0x01000000u; }

/* AICA RAM through its mapped address (the P2 view at 0xA0800000) */
static void *ram_ptr(uint32_t a) { return (void *)(uintptr_t)(0xA0000000u | (a & 0x1FFFFFFFu)); }

static uint32_t g2_read(uint32_t a, int size)
{
    if (is_reg(a)) return ika_aica_rd(0xA0000000u | (a & 0x1FFFFFFFu), size);
    if (is_ram(a)) {
        ika_aica_pump(128);
        a = (uint32_t)(uintptr_t)ram_ptr(a);
    }
    return size == 4 ? *(volatile uint32_t *)(uintptr_t)a
         : size == 2 ? *(volatile uint16_t *)(uintptr_t)a : *(volatile uint8_t *)(uintptr_t)a;
}

static void g2_write(uint32_t a, uint32_t v, int size)
{
    if (is_reg(a)) { ika_aica_wr(0xA0000000u | (a & 0x1FFFFFFFu), v, size); return; }
    if (is_ram(a)) { a = (uint32_t)(uintptr_t)ram_ptr(a); ika_aica_code_dirty(); }
    if (size == 4) *(volatile uint32_t *)(uintptr_t)a = v;
    else if (size == 2) *(volatile uint16_t *)(uintptr_t)a = (uint16_t)v;
    else *(volatile uint8_t *)(uintptr_t)a = (uint8_t)v;
}

static void unit_copy(uint32_t s, uint32_t d, int size, int from_g2)
{
    uint32_t v;
    if (from_g2) {
        v = g2_read(s, size);
        if (size == 4) *(uint32_t *)(uintptr_t)d = v;
        else if (size == 2) *(uint16_t *)(uintptr_t)d = (uint16_t)v;
        else *(uint8_t *)(uintptr_t)d = (uint8_t)v;
    } else {
        v = size == 4 ? *(uint32_t *)(uintptr_t)s : size == 2 ? *(uint16_t *)(uintptr_t)s : *(uint8_t *)(uintptr_t)s;
        g2_write(d, v, size);
    }
}

static int g2_copy(void *src, void *dst, int size, int count, int src_mode, int dst_mode, int from_g2)
{
    uint32_t s = (uint32_t)(uintptr_t)src, d = (uint32_t)(uintptr_t)dst;
    int i;
    if (size != 1 && size != 2 && size != 4) size = 4;
    for (i = 0; i < count; i++) {
        unit_copy(s, d, size, from_g2);
        if (src_mode) s += (uint32_t)size;
        if (dst_mode) d += (uint32_t)size;
    }
    return 0;
}

/* 8C02B094: from the G2 bus (the AICA) to memory */
int FUN_8c02b094(void *src, void *dst, int size, int count, int src_mode, int dst_mode)
{
    return g2_copy(src, dst, size, count, src_mode, dst_mode, 1);
}

/* 8C02B450: from memory to the G2 bus (the AICA) */
int FUN_8c02b450(void *src, void *dst, int size, int count, int src_mode, int dst_mode)
{
    return g2_copy(src, dst, size, count, src_mode, dst_mode, 0);
}

/* ---- Shinobi's G2 DMA (to the AICA's RAM), as the sound library uses it ----
   8C02AAD4 opens a channel (its handle into *ch), 8C02AD48 sets a transfer up (the AICA RAM address, the source, the
   size, and the end callback with its argument), 8C02AF68 starts it, 8C02AA84 says whether the channel is busy and
   8C02A9F8 serves it. Here the copy is done at once when the transfer starts; its end (the callback, which clears the
   library's "being transferred" handle) comes the next time the channel is asked about or served, as on the board
   it comes after the start returns: never inside the start, since the library marks the transfer as running only
   after the start returns. */
typedef struct {
    uint32_t dst, src, size;
    void (*cb)(void *);
    void *arg;
    int set, pending;
} G2Dma;
static G2Dma g2dma;

static void g2dma_finish(void)
{
    if (g2dma.pending) {
        g2dma.pending = 0;
        if (g2dma.cb) g2dma.cb(g2dma.arg);
    }
}

void ika_g2dma_irq(void) { g2dma_finish(); }

int FUN_8c02aad4(void **ch, int unused)
{
    (void)unused;
    *ch = &g2dma;
    return 0;
}

int FUN_8c02ad48(void *ch, uint32_t dst, uint32_t src, uint32_t size, int a, int b, int c, void (*cb)(void *), void *arg)
{
    (void)ch; (void)a; (void)b; (void)c;
    g2dma_finish();                                   /* a transfer still owed its end gets it first */
    g2dma.dst = dst; g2dma.src = src; g2dma.size = size; g2dma.cb = cb; g2dma.arg = arg; g2dma.set = 1;
    return 0;
}

int FUN_8c02af68(void *ch, int unused)
{
    (void)ch; (void)unused;
    if (!g2dma.set) return 0;
    if (is_ram(g2dma.dst)) { memcpy(ram_ptr(g2dma.dst), (void *)(uintptr_t)g2dma.src, g2dma.size); ika_aica_code_dirty(); }
    else memcpy((void *)(uintptr_t)g2dma.dst, (void *)(uintptr_t)g2dma.src, g2dma.size);
    g2dma.set = 0;
    g2dma.pending = 1;
    return 0;
}

int FUN_8c02aa84(void *ch, int *busy)
{
    (void)ch;
    g2dma_finish();                                   /* done by the time anyone asks */
    if (busy) *busy = 0;
    return 0;
}

int FUN_8c02a9f8(void *ch)
{
    (void)ch;
    g2dma_finish();
    return 0;
}

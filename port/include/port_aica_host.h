/* port_aica_host.h (the port's, included by match/include/port_aica.h when not on the SH-4): the AICA's registers
   (0xA0700000-0xA07FFFFF) go to the emulated chip (port/snd/aica.c), the G2 bus's (0xA05F6800-0xA05F68FF) are
   answered as the hardware would (host/snd_host.c: FIFO always empty, DMA done; the page's other words are plain
   memory at 0xA05F0000). The AICA's RAM, 0xA0800000 on, is plain memory the C uses directly. */
#ifndef PORT_AICA_HOST_H
#define PORT_AICA_HOST_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
uint32_t ika_aica_rd(uint32_t addr, int size);
void ika_aica_wr(uint32_t addr, uint32_t v, int size);
void ika_aica_pump(int cycles);
#ifdef __cplusplus
}
#endif
/* a polling read of AICA RAM (match/include/port_aica.h's AICA_POLL*): the ARM7 runs a little first, then the plain
   read, so a loop waiting for the sound driver can end */
static inline uint32_t ika_aica_poll(uint32_t addr, int size)
{
    ika_aica_pump(128);
    return size == 4 ? *(volatile uint32_t *)(uintptr_t)addr
         : size == 2 ? *(volatile uint16_t *)(uintptr_t)addr : *(volatile uint8_t *)(uintptr_t)addr;
}
#define AICA_RD32(a)     ((uint32_t)ika_aica_rd((uint32_t)(a), 4))
#define AICA_RD16(a)     ((uint16_t)ika_aica_rd((uint32_t)(a), 2))
#define AICA_RD8(a)      ((uint8_t)ika_aica_rd((uint32_t)(a), 1))
#define AICA_WR32(a, v)  ika_aica_wr((uint32_t)(a), (uint32_t)(v), 4)
#define AICA_WR16(a, v)  ika_aica_wr((uint32_t)(a), (uint32_t)(v) & 0xFFFF, 2)
#define AICA_WR8(a, v)   ika_aica_wr((uint32_t)(a), (uint32_t)(v) & 0xFF, 1)
#define AICA_POLL32(a)   ((uint32_t)ika_aica_poll((uint32_t)(a), 4))
#define AICA_POLL16(a)   ((uint16_t)ika_aica_poll((uint32_t)(a), 2))
#define AICA_POLL8(a)    ((uint8_t)ika_aica_poll((uint32_t)(a), 1))
#endif

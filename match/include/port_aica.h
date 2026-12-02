/* port_aica.h: the AICA (the sound chip) and the G2 bus as Sega's sound library reaches them. Every access in match/src
   to the AICA's registers (0xA0700000-0xA07FFFFF) or the G2 bus's registers (0xA05F6800-0xA05F68FF) goes through these
   macros and nowhere else. The AICA's RAM (0xA0800000 on) is plain memory to the C: the port maps it at that address,
   shared with its emulated AICA, so ordinary loads, stores and copies there stay as they are.
   On the SH-4 (the game's compiler) they are volatile accesses at the address; the native port has its own,
   port/include/port_aica_host.h, which gives them to its emulated AICA (a quoted include of this file always finds it
   here first, so the port's is included from here). */
#ifndef PORT_AICA_H
#define PORT_AICA_H

#include "sdk.h"

#ifdef __MWERKS__
#define AICA_RD32(a)     (*(volatile Uint32 *)(a))
#define AICA_RD16(a)     (*(volatile Uint16 *)(a))
#define AICA_RD8(a)      (*(volatile Uint8 *)(a))
#define AICA_WR32(a, v)  (*(volatile Uint32 *)(a) = (Uint32)(v))
#define AICA_WR16(a, v)  (*(volatile Uint16 *)(a) = (Uint16)(v))
#define AICA_WR8(a, v)   (*(volatile Uint8 *)(a) = (Uint8)(v))
/* a read of the AICA's RAM in a loop that waits for the sound driver (the ARM7) to change it: on the SH-4 a plain
   volatile read; the port runs its emulated ARM7 a little before each one, so the wait can end. Every such polling
   read goes through these (a read of AICA RAM outside a wait stays plain). */
#define AICA_POLL32(a)   (*(volatile Uint32 *)(a))
#define AICA_POLL16(a)   (*(volatile Uint16 *)(a))
#define AICA_POLL8(a)    (*(volatile Uint8 *)(a))
#else
#include <port_aica_host.h>
#endif

#endif

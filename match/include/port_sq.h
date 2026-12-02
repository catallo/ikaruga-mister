/* port_sq.h: the SH-4's store queues (0xE0000000-0xE000003F), as Ninja and Kamui use them: 32-byte blocks written
   word by word, then sent to the PowerVR with pref. Every store-queue write and send in match/src goes through
   these two macros and nowhere else. The port has its own, port/include/port_sq_host.h, included below when not on the SH-4: there the
   queue is plain memory the port's PowerVR code reads, and SQ_SEND does what the port needs. */
#ifndef PORT_SQ_H
#define PORT_SQ_H

#include "sdk.h"

#ifdef __MWERKS__
/* the SH-4 (the game's compiler): the queue's address as the code computes it (a 32-byte block's first word), as
   a pointer to its words */
#define SQ_PTR(addr)   ((volatile Uint32 *)(addr))

/* pref @p: sends the 32 bytes at p (32-byte aligned) to the PowerVR; the SH-4 does it in the background */
static inline void sq_send_block(register void *p)
{
    asm {
        pref @p
    }
}
#define SQ_SEND(p)     sq_send_block((void *)(p))

/* the store-queue address n words after the queue's block at p (the next block's, for n = 8), as a pointer: on the
   SH-4 plain pointer arithmetic; natively p is the port's buffer, and this gives the queue's address instead */
#define SQ_AFTER(p, n) ((Uint32 *)((p) + (n)))
#else
/* the native build: the port's queue (port/include/port_sq_host.h); a quoted include of this file always finds
   it here first, so the port's is included from here */
#include <port_sq_host.h>
#endif

#endif

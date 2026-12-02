/* port_sq_host.h (the port's, included by match/include/port_sq.h when not on the SH-4): the SH-4's store queues, which Ninja and Kamui write the PowerVR's parameter stream to
   32 bytes at a time and send with `pref`. The decompiled C does every store-queue write through these two:
     SQ_PTR(addr)  a host buffer of 8 words for the queue at addr (0xE0000000 + bits 25-5 = the destination, bit 5
                   picks SQ0 or SQ1)
     SQ_SEND(p)    the `pref` of that queue: its 32 bytes go to host/ta.c (the TA FIFO, or texture memory when the
                   queue's area was set to it with ika_sq_area) */
#ifndef PORT_SQ_HOST_H
#define PORT_SQ_HOST_H
#ifdef __cplusplus
extern "C" {
#endif
unsigned int *ika_sq_ptr(unsigned int addr);
void ika_sq_send(const void *p);
/* QACR's area: 0x10 the TA's polygon FIFO (the default), 0x11 and others the PowerVR's texture memory */
void ika_sq_area(int sq, unsigned area);
#ifdef __cplusplus
}
#endif
/* the store-queue address of the word n after p, a pointer from ika_sq_ptr (the queue's own address, not the buffer's:
   the code that hands it on writes there through SQ_PTR again); any other p is a plain address */
unsigned int ika_sq_addr(const volatile void *p, int n);
#ifndef SQ_AFTER
#define SQ_AFTER(p, n) ((Uint32 *)(unsigned long)ika_sq_addr((p), (n)))
#endif
#ifndef SQ_PTR
#define SQ_PTR(addr) ika_sq_ptr((unsigned int)(addr))
#define SQ_SEND(p) ika_sq_send((const void *)(p))
#endif
#endif

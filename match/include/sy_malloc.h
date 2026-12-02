/* sy_malloc.h: the program's heap (Sega's syMalloc library, sg_maloc.h): the blocks it gives out, the list of the free
   ones, and the routines. The library's own header (sg_maloc.h, in sdk.h) declares the entry points; this file adds
   the heap's state and the default routines. */
#ifndef SY_MALLOC_H
#define SY_MALLOC_H

#include "sdk.h"

/* a block: a 32-byte header, then its data. The header's first word is the link to the next free block (free blocks
   only), its second word the block's size in 32-byte units, header included. */
typedef struct SyHeapBlock {
    struct SyHeapBlock *next;   /* +0x00: the next free block in address order (the list is circular through the head) */
    Uint32 units;               /* +0x04: the size in 32-byte units, the header's 32 bytes included */
    Uint8 unk_08[24];           /* +0x08 to +0x1F: not used by these routines */
} SyHeapBlock;

extern SyHeapBlock sy_heap_head;        /* 8C11B170: the head of the free list; its size is 0 */
extern SyHeapBlock *sy_rover;           /* 8C11B190: the block the search for a free one starts after */
extern Uint8 *sy_heap_start;            /* 8C11B194: the start of the heap (32-byte aligned) */
extern Uint32 sy_heap_bytes;            /* 8C11B198: the heap's size in bytes (a multiple of 32) */
extern Uint8 *sy_heap_base;             /* 8C11B19C: the start again: realloc checks an address against the heap */
extern SYS_MALLOC_IF *sy_mall_if;       /* 8C11B16C: the routines in use (sygMallocIF unless changed) */
extern SYS_MALLOC_IF sygMallocIF;       /* 8C0D72CC: the default routines (the table in the program's data) */

/* the interrupt mask (Sh4_mwerks.h's get_imask and set_imask: STC SR and LDC, as Sega's code has them) */

/* the default routines, which the interface sygMallocIF names (the four of syMalloc_.obj) */
void *syMalloc_default_malloc(Uint32 nbytes);                   /* 8C02D6DA */
void syMalloc_default_free(void *ap);                           /* 8C02D7A8 */
void *syMalloc_default_realloc(void *op, Uint32 nbytes);        /* 8C02D860 */
void *syMalloc_default_calloc(Uint32 nobj, Uint32 size);        /* 8C02DA08 */

#endif

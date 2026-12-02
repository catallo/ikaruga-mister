/* sy_malloc.c: the program's heap (Sega's syMalloc library): the memory the program takes and gives back, in 32-byte
   units. A block is a 32-byte header and its data. The free blocks form one circular list in address order, from the
   head (sy_heap_head); the rover (sy_rover) is where the search for a free block starts. Each routine raises the
   interrupt mask while the list changes, and puts it back as it found it (Sega's code does so). The wrappers malloc,
   free, calloc, realloc, syCalloc and syRealloc call through sy_mall_if (sygMallocIF unless it is changed). */
#include "sy_malloc.h"

/* natively the C library's own malloc, free, realloc and calloc are the host's (SDL's and the C library's own blocks
   come from them), so the program's wrappers of those names take others there (sy_c_malloc ...); the game's C calls
   syMalloc and syFree, defined at the end of this file for the native build. On the SH-4 the names are the program's */
#ifdef __MWERKS__
#define SY_LIBC(name) name
#else
#define SY_LIBC(name) sy_c_##name
#endif

/* 8C02D5F8: the heap from heap for size bytes: the whole of it is one free block, after the head */
void syMallocInit(void *heap, Uint32 size)
{
    Uint32 bytes;

    sy_heap_start = (Uint8 *)(((Uint32)heap + 31) & 0xFFFFFFE0u);
    bytes = size & 0xFFFFFFE0u;
    sy_heap_bytes = bytes;
    sy_rover = &sy_heap_head;
    sy_heap_head.next = &sy_heap_head;
    sy_heap_head.units = 0;
    sy_heap_base = sy_heap_start;
    syMallocChangeIF(0);
    ((SyHeapBlock *)sy_heap_start)->units = bytes >> 5;
    SY_LIBC(free)(sy_heap_start + 32);
}

/* 8C02D63E: the interface the routines take their work from: the one given, or the default when given 0. Returns the
   one it replaces */
SYS_MALLOC_IF *syMallocChangeIF(SYS_MALLOC_IF *mallocIF)
{
    SYS_MALLOC_IF *old = sy_mall_if;

    if (mallocIF == 0) {
        sy_mall_if = &sygMallocIF;
    } else {
        sy_mall_if = mallocIF;
    }
    return old;
}

/* 8C02D6D0: malloc, through the interface */
void *SY_LIBC(malloc)(size_t nbytes)
{
    return sy_mall_if->malloc(nbytes);
}

/* 8C02D79E: free, through the interface */
void SY_LIBC(free)(void *ap)
{
    sy_mall_if->free(ap);
}

/* 8C02D84C: realloc, through the interface */
void *SY_LIBC(realloc)(void *op, size_t nbytes)
{
    return sy_mall_if->realloc(op, nbytes);
}

/* 8C02D9F2: calloc, through the interface */
void *SY_LIBC(calloc)(size_t nobj, size_t size)
{
    return sy_mall_if->calloc(nobj, size);
}

/* 8C02D842: syRealloc, through the interface */
void *syRealloc(void *op, Uint32 nbytes)
{
    return sy_mall_if->realloc(op, nbytes);
}

/* 8C02D9E8: syCalloc, through the interface */
void *syCalloc(Uint32 nobj, Uint32 size)
{
    return sy_mall_if->calloc(nobj, size);
}

/* 8C02D6DA: a block for nbytes bytes, with its header: the search runs round the free list from the rover's next
   block, and the first free block that is big enough gives its end (or, when it is exactly the size, the whole block
   leaves the list). The rover becomes the block before the one taken. The rover itself is tried last. 0 when none is */
void *syMalloc_default_malloc(Uint32 nbytes)
{
    Uint32 units;
    SyHeapBlock *prev, *cur;
    Uint32 old;

    old = get_imask();
    set_imask(15);
    units = ((nbytes + 31) >> 5) + 1;
    prev = sy_rover;
    cur = prev->next;
    for (;;) {
        if (cur->units >= units) {
            if (cur->units == units) {
                prev->next = cur->next;
            } else {
                cur->units -= units;
                cur = cur + cur->units;
                cur->units = units;
            }
            sy_rover = prev;
            set_imask(old);
            return cur + 1;
            set_imask(old);
            return cur + 1;
        }
        if (cur == sy_rover) break;
        prev = cur;
        cur = cur->next;
    }
    set_imask(old);
    return 0;
}

/* 8C02D7A8: gives back the block of ap, merging it with the free blocks next to it (after it, and before it); the
   rover is left at the free block before it. ap 0 does nothing */
void syMalloc_default_free(void *ap)
{
    SyHeapBlock *b, *r, *n;
    Uint32 old;

    old = get_imask();
    set_imask(15);
    if (ap != 0) {
        b = (SyHeapBlock *)ap - 1;
        r = sy_rover;
        while ((b <= r || r->next <= b) && (r < r->next || (b <= r && r->next <= b))) {
            r = r->next;
        }
        n = r->next;
        if (b + b->units == n) {            /* the free block after b is next to it: one block */
            b->units += n->units;
            b->next = n->next;
        } else {
            b->next = n;
        }
        if (r + r->units == b) {            /* b is next to the free block before it: one block */
            r->units += b->units;
            r->next = b->next;
        } else {
            r->next = b;
        }
        sy_rover = r;
    }
    set_imask(old);
}

/* 8C02D860: the block of op resized to nbytes. A smaller or equal block, and a bigger one whose free neighbours (the
   free blocks before and after it, merged with it) would be big enough, is given back and taken again (the data is
   moved to where the new block is, its first part kept); a block that cannot grow that way gives 0, and the old block
   is left as it was. The data moves 32 bytes at a time, from the top down when the new block is above the old and
   from the bottom up otherwise, so that an overlap is copied right. (Sega's routine calls _quick_evn_mvn for each
   chunk; here the words are copied in line, which moves the same words) */
void *syMalloc_default_realloc(void *op, Uint32 nbytes)
{
    Uint32 units;
    SyHeapBlock *b, *cur, *prev;
    Uint8 *newp;
    Uint32 old, total, copy, w;
    Uint8 *end, *d8, *s8;
    Uint32 *d, *s;

    old = get_imask();
    set_imask(15);
    units = ((nbytes + 31) >> 5) + 1;
    b = (SyHeapBlock *)op - 1;
    if (b->units < units) {
        /* a bigger block: a free block big enough by itself, or the free blocks next to b that with b make enough */
        Sint32 found = 0;

        total = b->units;
        for (cur = sy_rover->next; cur != sy_rover &&
             ((cur >= (SyHeapBlock *)sy_heap_base &&
               cur <= (SyHeapBlock *)(sy_heap_base + sy_heap_bytes)) || cur == &sy_heap_head);
             cur = cur->next) {
            if (cur->units >= units) {
                found = 1;
                break;
            }
            if (cur + cur->units == b) total += cur->units;
            if (b + b->units == cur) total += cur->units;
            if (total >= units) {
                found = 1;
                break;
            }
        }
        if (!found) {
            set_imask(old);
            return 0;
        }
    }
    copy = (b->units < units) ? b->units : units;
    free(op);
    prev = sy_rover;
    cur = prev->next;
    while (cur->units < units) {
        if (cur == sy_rover) {
            set_imask(old);
            return 0;
        }
        prev = cur;
        cur = cur->next;
    }
    if (cur->units == units) {
        prev->next = cur->next;
    } else {
        cur->units -= units;
        cur = cur + cur->units;
    }
    newp = (Uint8 *)(cur + 1);
    if ((Uint8 *)op != newp) {
        if ((Uint8 *)op >= newp) {
            if ((Uint8 *)op > newp) {
                end = (Uint8 *)cur + 32 * copy;
                d8 = newp;
                s8 = (Uint8 *)op;
                if (!(d8 >= end)) {
                    do {
                        d = (Uint32 *)d8;
                        s = (Uint32 *)s8;
                        for (w = 0; w < 8; w++) d[w] = s[w];
                        d8 += 32;
                        s8 += 32;
                    } while (!(d8 >= end));
                }
            }
        } else {
            d8 = newp + 32 * (copy - 2);
            s8 = (Uint8 *)op + 32 * (copy - 2);
            if (d8 >= newp) {
                do {
                    d = (Uint32 *)d8;
                    s = (Uint32 *)s8;
                    for (w = 0; w < 8; w++) d[w] = s[w];
                    d8 -= 32;
                    s8 -= 32;
                } while (d8 >= newp);
            }
        }
    }
    cur->units = units;
    sy_rover = prev;
    set_imask(old);
    return newp;
}

/* 8C02DA08: nobj objects of size bytes, from malloc, zeroed: every word from the start up to the first word past the
   end (the bytes past the end of a last partial word too), as Sega's code does */
void *syMalloc_default_calloc(Uint32 nobj, Uint32 size)
{
    Uint32 total;
    Uint32 old, off;
    Uint8 *p, *q;

    old = get_imask();
    set_imask(15);
    total = nobj * size;
    p = malloc(total);
    if (p == 0) {
        set_imask(old);
        return 0;
    }
    off = 0;
    if (total != 0) {
        do {
            *(Uint32 *)(p + off) = 0;
            off += 4;
        } while (off < total);
    }
    off -= 4;
    q = p + off;
    total &= 3;                 /* the bytes past the last whole word */
    if (!(off >= total)) {
        do {
            *q = 0;
            q++;
            off++;
        } while (!(off >= total));
    }
    set_imask(old);
    return p;
}

#ifndef __MWERKS__
/* 8C02D6C6 syMalloc and 8C02D794 syFree: a jump through the interface's first and second routines (two instructions
   each; the harness puts its own allocator at these two addresses, so they have no test there). The native build's */
void *syMalloc(Uint32 nbytes)
{
    return sy_mall_if->malloc(nbytes);
}

void syFree(void *ap)
{
    sy_mall_if->free(ap);
}
#endif

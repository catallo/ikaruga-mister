/* own_sys.c: the port's own system start, heap and clock (OWNLIB_PLAN.md), in place of the system library's files
   sbinit.c, sb_teardown.c, sy_malloc.c, sy_rtc.c, sy_sys.c, gd_ci.c and gd_fs.c.

   The heap is the one in Kernighan and Ritchie's book: the free blocks in one ring in address order, the first one
   that fits taken from where the last search ended, a block given back joined to its free neighbours. Its units are
   32 bytes, a block's header one of them, and a block is cut from the top end of a free one: so every block is where
   the arcade's is, and the memory the game does not set before reading it has what it had there. The ring's head stays
   at the arcade's place in the game's memory, below the heap as the address order wants it. Interrupts are masked
   while the ring changes, and lowering the mask again is where the port delivers one that was waiting.

   The rest of the arcade's start (the fibers, the Maple bus, the callbacks, the GD-ROM's file system, the clock's
   chip) has nothing to start here: the port's disc is a folder (host/gdfs.c) and its board is host/jvs.c. There is no
   clock: the date is all zeros, as it has been in the port (the rankings' date stamps are 0). */
#include "sdk.h"

extern int get_imask(void);
extern int set_imask(int level);

/* ---- the heap ---- */
typedef struct block {
    struct block *next;         /* the next free block (a free block's only) */
    Uint32 units;               /* its size in 32-byte units, this header's included */
    Uint32 unused[6];
} BLOCK;

extern BLOCK sy_heap_head;      /* the ring's head, of no size: at 8C11B170 */
static BLOCK *rover;            /* the free block the next search starts after */

/* the heap is the size bytes from heap, to whole units: one free block */
void syMallocInit(void *heap, Uint32 size)
{
    BLOCK *all = (BLOCK *)(((Uint32)heap + 31) & ~31u);

    sy_heap_head.next = &sy_heap_head;
    sy_heap_head.units = 0;
    rover = &sy_heap_head;
    all->units = size >> 5;
    syFree(all + 1);
}

void *syMalloc(Uint32 nbytes)
{
    Uint32 units = ((nbytes + 31) >> 5) + 1;
    int mask = get_imask();
    BLOCK *before, *b;

    set_imask(15);
    before = rover;
    for (b = before->next; b->units < units; before = b, b = b->next)
        if (b == rover) {       /* once round: none fits */
            set_imask(mask);
            return 0;
        }
    if (b->units == units) {
        before->next = b->next;
    } else {                    /* its top end */
        b->units -= units;
        b += b->units;
        b->units = units;
    }
    rover = before;
    set_imask(mask);
    return b + 1;
}

void syFree(void *ap)
{
    int mask = get_imask();

    set_imask(15);
    if (ap != 0) {
        BLOCK *b = (BLOCK *)ap - 1, *p = rover;

        /* the free block before it in the ring: b is between p and the next, or past the ring's end at either side */
        while (!(b > p && b < p->next) && !(p >= p->next && (b > p || b < p->next))) p = p->next;
        if (b + b->units == p->next) {      /* joined to the free block after it */
            b->units += p->next->units;
            b->next = p->next->next;
        } else {
            b->next = p->next;
        }
        if (p + p->units == b) {            /* and to the one before */
            p->units += b->units;
            p->next = b->next;
        } else {
            p->next = b;
        }
        rover = p;
    }
    set_imask(mask);
}

/* ---- the start and the end ---- */
extern Uint8 *DAT_8c0d5774;     /* the end of the program's own data, in its image */
#define RAM_END 0x8E000000u     /* the NAOMI's 32 MB */

/* the heap is the memory from the end of the program's data to the end of the NAOMI's; interrupts are let in */
void sbInitSystem(void)
{
    Uint32 from = (((Uint32)DAT_8c0d5774 | 0x80000000u) + 31) & ~31u;

    set_imask(15);
    syMallocInit((void *)from, RAM_END - from);
    set_imask(0);
}

void sbExitSystem(void)
{
    set_imask(15);
}

/* the arcade's way back to the NAOMI's own program after the game's end: the port's ends in the host's */
void sy_hw_ff_and_stop(void)
{
}

/* ---- the clock, the memory card, the disc ---- */
Sint32 syRtcGetDate(SYS_RTC_DATE *date)
{
    date->dayofweek = 0;
    date->ageofmoon = 0;
    return 0;
}

/* a date as seconds: 365 days a year from 1950 and a day for each leap year since 1948, the days before the month,
   the day, the time */
void syRtcDateToCount(const SYS_RTC_DATE *date, Uint32 *count)
{
    static const Uint16 before[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    Uint32 since = (Uint32)date->year - 1948;
    Sint32 days = (Sint32)(since >> 2) + ((Sint32)date->year - 1950) * 365;

    if ((since & 3) == 0 && date->month < 3) days--;
    days += before[(date->month - 1) % 12u] + date->day - 1;
    *count = ((days * 24 + date->hour) * 60 + date->minute) * 60 + date->second;
}

/* no memory card */
Sint32 buIsReady(Sint32 unit)
{
    return 0;
}

/* the disc mounted again after a read was given up: a folder needs none (-1, as the port's has answered) */
Sint32 gdFsReMount(void)
{
    return -1;
}

/* watch.c: the watch lists: four lists (slots) of up to 256 works, each counted by a byte. watch_add puts a work in
   a slot, watch_remove takes one out (the ones after it move down), and watch_update, the reaper task on list 3,
   takes out those whose task has ended (its dying byte is set). watch_create_q makes the reaper. */
#include "sdk.h"
#include "task.h"
#include "watch.h"

extern Uint8 DAT_8c1ffde4[4];                      /* 8C1FFDE4: the count of each slot */
extern void *DAT_8c1ffde8[4 * 256];                 /* 8C1FFDE8: the works, 256 to a slot (0x400 bytes) */

/* 8C0905E4: a work into a slot (not if it is 0) */
void watch_add(Uint32 slot, void *work)
{
    if (work != 0) {
        slot = slot & 0xFF;
        DAT_8c1ffde8[slot * 0x100 + DAT_8c1ffde4[slot]] = work;
        DAT_8c1ffde4[slot] = DAT_8c1ffde4[slot] + 1;
    }
}

/* 8C090618: takes the work at index out of a slot: the works after it move down one, and the count goes down */
void watch_remove(Uint32 slot, Uint32 index)
{
    Uint32 n;
    Uint32 i;
    Uint32 last;

    slot = slot & 0xFF;
    n = DAT_8c1ffde4[slot];
    if (n > 1) {
        index = index & 0xFF;
        last = n - 1;
        if (index < last) {
            for (i = index; i < last; i++) {
                DAT_8c1ffde8[slot * 0x100 + i] = DAT_8c1ffde8[slot * 0x100 + i + 1];
            }
        }
    }
    DAT_8c1ffde4[slot] = DAT_8c1ffde4[slot] - 1;
}

/* 8C0906C8: the reaper: in each slot, the works whose task has ended (its dying byte, at -0x17 from the work) are
   taken out */
void watch_update(void *work)
{
    Uint32 slot;
    Uint32 i;

    for (slot = 0; slot < 4; slot++) {
        i = 0;
        while ((i & 0xFF) < DAT_8c1ffde4[slot]) {
            if (((Uint8 *)DAT_8c1ffde8[slot * 0x100 + i] - 0x17)[0] == 0) {
                i++;
            } else {
                watch_remove(slot, i);
            }
        }
    }
}

/* 8C090740: clears the four counts and makes the reaper (watch_update, list 3, work 4, level 200) */
void watch_create_q(void)
{
    void *w;

    DAT_8c1ffde4[0] = 0;
    DAT_8c1ffde4[1] = 0;
    DAT_8c1ffde4[2] = 0;
    DAT_8c1ffde4[3] = 0;
    w = task_create(watch_update, 0, 4, 3);
    if (w != 0) {
        ((Task *)((Uint8 *)w - sizeof(Task)))->level = 200;
    }
}

/* 8C09092C: the count of a slot */
Uint8 watch_count(Uint32 slot)
{
    return DAT_8c1ffde4[slot & 0xFF];
}

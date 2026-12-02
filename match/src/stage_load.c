/* stage_load.c: stage 1's banks: each one loaded by its name, bank number and table (bank_load_ex; the
   background ones of stage 1 in order at the start, the first two at once and the rest in the background), freed
   when the stage ends, and the stage's lists cleared (task_list_end at level 0x80 for lists 3-5, then collide_init).
   Its opening is a wipe (wipe_create 4 << 16). */
#include "sdk.h"
#include "task.h"
#include "loader.h"
#include "wipe_fx.h"
#include "collide.h"
#include "stage_load.h"

extern LoadEntry PTR_8c0e7658[];        /* 8C0E7658: stage 1's BG00 table */
extern LoadEntry PTR_8c0e7718[];        /* 8C0E7718: BG01 */
extern LoadEntry PTR_8c0e73c4[];        /* 8C0E73C4: OBJ00 */
extern LoadEntry PTR_8c0e7484[];        /* 8C0E7484: OBJ01 */
extern LoadEntry PTR_8c0e77c4[];        /* 8C0E77C4: BG02 */
extern LoadEntry PTR_8c0e7834[];        /* 8C0E7834: BG02B */
extern LoadEntry PTR_8c0e786c[];        /* 8C0E786C: BG03 */
extern LoadEntry PTR_8c0e7568[];        /* 8C0E7568: BOSS */

/* 8C094498: the stage's lists (3 to 5) ended at level 0x80, and collision cleared */
void stage_clear_lists(void)
{
    Uint8 n = 3;

    do {
        task_list_end(n, 0x80);
        n++;
    } while (n < 6);
    collide_init();
}

/* 8C09499C: the stage's opening wipe */
void stage_wipe(void)
{
    wipe_create(0x40000);
}

/* 8C0949AC: stage 1's BG00 bank (bank 4), by name */
void stage_load_bg00(Sint32 async)
{
    bank_load_ex(async, "S01_BG00", 4, PTR_8c0e7658);
}

/* 8C0949C4: stage 1's BG01 bank (bank 5) */
void stage_load_bg01(Sint32 async)
{
    bank_load_ex(async, "S01_BG01", 5, PTR_8c0e7718);
}

/* 8C0949DC: stage 1's OBJ00 bank (bank 2) */
void stage_load_obj00(Sint32 async)
{
    bank_load_ex(async, "S01_OBJ00", 2, PTR_8c0e73c4);
}

/* 8C0949F4: stage 1's OBJ01 bank (bank 3) */
void stage_load_obj01(Sint32 async)
{
    bank_load_ex(async, "S01_OBJ01", 3, PTR_8c0e7484);
}

/* 8C094A0C: stage 1's BG02 bank (bank 6) */
void stage_load_bg02(Sint32 async)
{
    bank_load_ex(async, "S01_BG02", 6, PTR_8c0e77c4);
}

/* 8C094A24: stage 1's BG02B bank (bank 8) */
void stage_load_bg02b(Sint32 async)
{
    bank_load_ex(async, "S01_BG02B", 8, PTR_8c0e7834);
}

/* 8C094A3C: stage 1's BG03 bank (bank 7) */
void stage_load_bg03(Sint32 async)
{
    bank_load_ex(async, "S01_BG03", 7, PTR_8c0e786c);
}

/* 8C094A54: stage 1's boss bank (bank 3) */
void stage_load_boss(Sint32 async)
{
    bank_load_ex(async, "S01_BOSS", 3, PTR_8c0e7568);
}

/* 8C094A6C: the stage's first banks: BG00 and OBJ01 at once, BG01 in the background */
void stage_load_all(void)
{
    stage_load_bg00(0);
    stage_load_obj01(0);
    stage_load_bg01(1);
}

/* 8C094A94: frees bank 4 (stage 1's BG00) */
void stage_load_free(void)
{
    bank_free(4);
}

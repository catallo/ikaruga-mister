/* boot.c: scene 1, the boot: the version on the screen, the backup's check, and the wait before the attract
   (18000 frames or Start) */
#pragma enumsalwaysint on               /* the game's enums are an int wide (attract.c) */
#include "sdk.h"
#include "task.h"
#include "main.h"
#include "game.h"
#include "sprite2d.h"
#include "text.h"
#include "backup.h"
#include "loader.h"
#include "start.h"
#include "boot.h"

Sint32 syRtcGetDate(SYS_RTC_DATE *date);  /* Sega's syRtcGetDate (no name in names_sdk.tsv yet) */
int FUN_8c0731e8(int size, void *sdram);    /* Sega's NAOMI library: nlaInitUserBackup */

/* 8C080790: the boot wait's draw: the seconds left, and the picture: six sprites of bank 2, one of them
   darker */
void boot_wait_draw(BootWait *w)
{
    BootSprite s[6] = {
        { 0x20000, 0xFF, 320.0f, 0.0f, 1.0019f },
        { 0x20001, 0xFF, 320.0f, 70.0f, 1.0019f },
        { 0x20100, 0x96, 320.0f, 210.0f, 1.0019f },
        { 0x20002, 0xFF, 320.0f, 350.0f, 1.0019f },
        { 0x20003, 0xFF, 320.0f, 425.0f, 1.0019f },
        { 0x20004, 0xFF, 320.0f, 500.0f, 1.0019f },
    };
    Uint32 i;

    text_printf(14.0f, 12.0f, BSTR(0x00) /* "%d" */, w->frames / 60);
    for (i = 0; i < 6; i++) {
        ((Uint8 *)&draw_color_a)[3] = s[i].alpha;
        sprite_draw_pos(DRAW_COLOR_A, s[i].id, (SpritePos *)&s[i].x, 0);
    }
}

/* 8C080830: the boot wait, each frame: at Start or the end of the count, the attract begins: the title if a
   player may start, else scene 3 */
void boot_wait_update(BootWait *w)
{
    w->frames--;
    if ((pad1_q[0]->pressed & PAD_START) || w->frames == 0) {
        g_attract_q = 1;
        if (credit_info.Player[0].Status == 2 || credit_info.Player[1].Status == 2) g_mode = 2;
        else g_mode = 3;
    }
}

/* 8C080880: makes the boot wait's task: 18000 frames */
void boot_wait_create(void)
{
    BootWait *w = task_create((void (*)(void *))boot_wait_update, (void (*)(void *))boot_wait_draw,
                              sizeof(BootWait), 0);

    if (w != 0) {
        w->unk_00 = 0;
        w->frames = 18000;
    }
}

/* 8C0808B4: the boot screen's lines: the version, the copyright, "Now,System is starting..." */
void boot_title_draw(void)
{
    text_printf(1.0f, 1.0f, BSTR(0x03) /* "Ikaruga Ver %s" */, DAT_8c0dd98c);
    text_printf(1.0f, 2.0f, BSTR(0x12) /* "(C) Treasure,2001" */);
    text_printf(1.0f, 4.0f, BSTR(0x24) /* "Now,System is starting..." */);
}

/* 8C080904: scene 1, the boot: the clock read, the boot screen, banks 1 (COMDAT) and 2 (WARNDAT) loaded, the
   backup checked (if it cannot be used, a message and the game stops; if it is new, its defaults), the menus'
   state reset and the boot wait made. Returns 0 (run its tasks) */
Sint32 mode01_boot(void)
{
    Uint32 count;
    SYS_RTC_DATE date;

    syRtcGetDate(&date);
    syRtcDateToCount(&date, &count);
    njStartDraw();
    boot_title_draw();
    njRender();
    bank_load_now_cb(BSTR(0x1A3) /* "COMDAT" */, 1, DAT_8c0de208, 0);
    bank_load_now(BSTR(0x1AA) /* "WARNDAT" */, 2, DAT_8c0de194);
    switch (FUN_8c0731e8(sizeof(Backup), &backup)) {
    case -1:
        njStartDraw();
        text_printf(1.0f, 1.0f, BSTR(0x1B2) /* "Can't use Backup!" */);
        text_printf(1.0f, 2.0f, BSTR(0x1C4) /* "Please check your system." */);
        njRender();
        for (;;)
            ;
    case 3:
        backup_default();
    case 0:
        backup_apply();
        break;
    }
    menu_reset();
    boot_wait_create();
    g_attract_q = 0;
    return 0;
}

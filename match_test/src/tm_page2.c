/* tm_page2.c: two of the test program's GAME TEST MENU pages (tm_page2.h): GAME ASSIGNMENTS and BACKUP DATA CLEAR. */
#include "sdk.h"
#include "tm_pages_b.h"
#include "tm_backup.h"
#include "tm_page2.h"

/* tm_text_printf takes its format and its numbers on the stack, after four integer registers that are not used: the
   callers give 0 for them (as tm_pages_a.c does), so they are called through these types */
typedef void (*TmTextS)(Float x, Float y, Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, const char *fmt);
typedef void (*TmTextSS)(Float x, Float y, Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, const char *fmt,
                         const char *s);
typedef void (*TmTextSI)(Float x, Float y, Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, const char *fmt,
                         Sint32 n);

/* 8C04E5DC: the GAME ASSIGNMENTS page: its title, the four rows (DIFFICULTY, EXTEND, PLAYER STOCK, EXIT) with their
   values, and the cursor's mark. The change input (tm_flags_b) changes the row the cursor is on: difficulty and extend
   go round their four names, the player stock goes round 1 to 9; on EXIT it leaves for the menu's page 0, the cursor
   on row 1. The move input (tm_flags_a) moves the cursor down a row, round to 0 after 3. Returns 0. */
Sint32 tm_assign_page(TmPageWork *st)
{
    Sint32 i;

    tm_text_printf(7.0f, 7.0f, tm_msgs + 0x3c);
    for (i = 0; i < 4; i++)
        tm_text_printf(4.0f, (Float)(i * 3 + 13), tm_assign_labels[i]);
    tm_text_printf(15.0f, 13.0f, tm_msgs + 0x185, tm_difficulty_names[tm_probe_buf[19]]);
    tm_text_printf(12.0f, 16.0f, tm_msgs + 0x18b, tm_extend_names[tm_probe_buf[20]]);
    tm_text_printf(26.0f, 19.0f, tm_msgs + 0x190, (Sint32)tm_probe_buf[18]);
    tm_text_printf(2.0f, (Float)(st->cursor * 3 + 13), tm_msgs + 0x82);
    tm_text_printf(3.0f, 30.0f, tm_msgs + 0x84);
    tm_text_printf(5.0f, 31.0f, tm_msgs + 0x9f);

    if (tm_flags_b[2] != 0) {
        if (st->cursor == 0) {
            tm_probe_buf[19] = tm_probe_buf[19] + 1;
            if (tm_probe_buf[19] == 4)
                tm_probe_buf[19] = 0;
        } else if (st->cursor == 1) {
            tm_probe_buf[20] = tm_probe_buf[20] + 1;
            if (tm_probe_buf[20] == 4)
                tm_probe_buf[20] = 0;
        } else if (st->cursor == 2) {
            tm_probe_buf[18] = tm_probe_buf[18] + 1;
            if (tm_probe_buf[18] > 9)
                tm_probe_buf[18] = 1;
        } else if (st->cursor == 3) {
            st->cursor = 1;
            st->page = 0;
        }
    } else if (tm_flags_a[2] != 0) {
        st->cursor = st->cursor + 1;
        if (st->cursor == 4)
            st->cursor = 0;
    }
    return 0;
}

/* 8C04ECC8: the BACKUP DATA CLEAR page: its title, YES(CLEAR) and NO (CANCEL) with the cursor's mark, and the
   instructions. The move input (tm_flags_a) toggles the choice, until the backup has been cleared. The change input
   (tm_flags_b) on YES clears the backup's table and counts and marks it done (then COMPLETED blinks, and the
   instructions say to press the test button to exit); on NO, or after it is done, it leaves for the menu's page 0 with
   the cursor on row 3. Returns 0. */
Sint32 tm_clear_page(TmPageWork *st)
{
    Sint16 b;

    tm_text_printf(6.0f, 7.0f, tm_msgs + 0x59);
    tm_text_printf(10.0f, 17.0f, tm_msgs + 0x248);
    if (st->done == 0) {
        tm_text_printf(10.0f, 19.0f, tm_msgs + 0x253);
    } else {
        b = st->blink;
        st->blink = b + 1;
        if ((b & 0x20) != 0)
            tm_text_printf(10.0f, 19.0f, tm_msgs + 0x25f);
    }
    tm_text_printf(8.0f, (Float)(st->cursor * 2 + 17), tm_msgs + 0x82);
    if (st->done == 0) {
        tm_text_printf(3.0f, 30.0f, tm_msgs + 0x84);
        tm_text_printf(5.0f, 31.0f, tm_msgs + 0x9f);
    } else {
        tm_text_printf(3.0f, 30.0f, tm_msgs + 0x22e);
    }

    if (tm_flags_b[2] != 0) {
        if (st->done != 0 || st->cursor != 0) {
            st->cursor = 3;
            st->page = 0;
        } else {
            tm_backup_init_table();
            tm_backup_clear_counts();
            st->done = st->done + 1;
        }
    } else if (tm_flags_a[2] != 0 && st->done == 0) {
        st->cursor = st->cursor + 1;
        st->cursor = st->cursor & 1;
    }
    return 0;
}

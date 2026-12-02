/* tm_page1.c: the GAME TEST MENU (page 0) and the INPUT TEST page (page 1) of the test program (tm_page1.h). */
#include "sdk.h"
#include "tm_page1.h"

/* 8C04E1EC: the GAME TEST MENU (page 0): its title, its five items with a '>' beside the one at the cursor, and the
   two lines at the foot. Service (the pressed edge of input line 2, tm_flags_a[2]) moves the cursor down, wrapping
   after the fifth item. Test (the pressed edge of input line 1, tm_flags_b[2]) chooses the item: EXIT (the fifth)
   backs up the data (tm_backup_wait) and returns -1; any other sets the page to the item's page, and the page
   after GAME ASSIGNMENTS and BOOKKEEPING, and BACKUP DATA CLEAR, is entered at a set cursor and sub. Returns 0. */
Sint32 tm_game_test_menu(TmPageState *st)
{
    TmMenuState *m = (TmMenuState *)st;
    Sint32 ret = 0;
    Sint32 i;

    tm_text_printf(8.0f, 7.0f, tm_msgs + 0x70);
    for (i = 0; i < 5; i++) {
        tm_text_printf(7.0f, (Float)(3 * i + 13), tm_msgs + 0x7F, tm_menu_items[i].text);
    }
    tm_text_printf(5.0f, (Float)(3 * m->cursor + 13), tm_msgs + 0x82);
    tm_text_printf(3.0f, 30.0f, tm_msgs + 0x84);
    tm_text_printf(5.0f, 31.0f, tm_msgs + 0x9F);

    if (tm_flags_b[2] != 0) {
        if (m->cursor == 4) {
            tm_backup_wait();
            ret = -1;
        } else {
            m->page = (Sint16)tm_menu_items[m->cursor].page;
            if (m->page == 2) {
                m->cursor = 3;
            } else if (m->page == 3) {
                m->sub = 0;
            } else if (m->page == 4) {
                m->cursor = 1;
                m->sub = 0;
            }
        }
    } else if (tm_flags_a[2] != 0) {
        m->cursor++;
        if (m->cursor == 5) {
            m->cursor = 0;
        }
    }
    return ret;
}

/* 8C04E378: the INPUT TEST page (page 1): its title, the PLAYER 1P 2P heading, the seven keys with ON or OFF for each
   pad (its held bit), the TEST and SERVICE lines (ON while the input line is on), and the note. Test and Service
   together (the TEST line's pressed edge and the SERVICE line on) return to the GAME TEST MENU: page 0, cursor 0.
   Returns 0. */
Sint32 tm_input_test(TmPageState *st)
{
    TmMenuState *m = (TmMenuState *)st;
    const char *pad0, *pad1, *line;
    Sint32 i;

    tm_text_printf(10.0f, 6.0f, tm_msgs + 0x31);
    tm_text_printf(8.0f, 10.0f, tm_msgs + 0xDA);
    for (i = 0; i < 7; i++) {
        tm_text_printf(7.0f, (Float)(2 * i + 12), tm_msgs + 0x7F, tm_key_items[i].name);
        pad0 = (((TmPad *)tm_menu_blocks[0])->held & tm_key_items[i].mask) != 0 ? tm_msgs + 0xF1 : tm_msgs + 0xF4;
        pad1 = (((TmPad *)tm_menu_blocks[1])->held & tm_key_items[i].mask) != 0 ? tm_msgs + 0xF1 : tm_msgs + 0xF4;
        tm_text_printf(16.0f, (Float)(2 * i + 12), tm_msgs + 0xE9, pad0, pad1);
    }
    tm_text_printf(7.0f, 26.0f, tm_msgs + 0xF8);
    line = tm_flags_b[0] != 0 ? tm_msgs + 0xF1 : tm_msgs + 0xF4;
    tm_text_printf(18.0f, 26.0f, tm_msgs + 0xFD, line);
    tm_text_printf(7.0f, 28.0f, tm_msgs + 0x101);
    line = tm_flags_a[0] != 0 ? tm_msgs + 0xF1 : tm_msgs + 0xF4;
    tm_text_printf(18.0f, 28.0f, tm_msgs + 0xFD, line);
    tm_text_printf(8.0f, 32.0f, tm_msgs + 0x109);
    tm_text_printf(4.0f, 33.0f, tm_msgs + 0x118);

    if (tm_flags_b[2] != 0 && tm_flags_a[0] != 0) {
        m->cursor = 0;
        m->page = 0;
    }
    return 0;
}

/* tm_page1.h: the GAME TEST MENU (page 0) and the INPUT TEST page (page 1) of the test program (match_test/src/tm_page1.c) */
#ifndef TM_PAGE1_H
#define TM_PAGE1_H

#include "sdk.h"
#include "tm_pages_a.h"         /* TmPad */
#include "tm_pages_b.h"         /* TmPageState, tm_text_printf, tm_msgs, tm_flags_a, tm_flags_b, tm_menu_blocks */
#include "tm_backup.h"          /* tm_backup_wait */

/* an item of the GAME TEST MENU (tm_menu_items): its text and the page it goes to (-1: EXIT) */
typedef struct {
    const char *text;           /* +0 */
    Sint32 page;                /* +4 */
} TmMenuItem;

/* a key of the INPUT TEST page (tm_key_items): its name and its bit in a pad's held word */
typedef struct {
    const char *name;           /* +0 */
    Uint32 mask;                /* +4 */
} TmKeyItem;

/* the page state as these two pages use it (the page state of tm_pages_b.h, with the fields after its +2 too):
   +0 the page number, +2 the GAME TEST MENU's cursor, +4 set to 0 when a page is entered */
typedef struct {
    Sint16 page;
    Sint16 cursor;
    Sint16 sub;
} TmMenuState;

extern TmMenuItem tm_menu_items[5];     /* 8C05E52C: the GAME TEST MENU's items */
extern TmKeyItem tm_key_items[7];       /* 8C05E554: the INPUT TEST's keys (UP, DOWN, RIGHT, LEFT, SHOT, CHANGE, START) */

Sint32 tm_game_test_menu(TmPageState *st);      /* 8C04E1EC: page 0 */
Sint32 tm_input_test(TmPageState *st);          /* 8C04E378: page 1 */

#endif
